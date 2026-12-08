#include "platform/X11Hotkey.h"

#include <QApplication>
#include <QDateTime>
#include <QSocketNotifier>
#include <QTimer>
#include <QtGui/qguiapplication_platform.h>

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XInput2.h>
#include <X11/keysym.h>

#include <initializer_list>

namespace {

bool g_grabDenied = false;

int grabErrorHandler(Display *, XErrorEvent *event)
{
    if (event->error_code == BadAccess)
        g_grabDenied = true;
    return 0;
}

// 重新注册失败后的重试节奏。
constexpr int kMaxGrabRetries = 5;
constexpr int kGrabRetryIntervalMs = 2000;
// 被动 grab 与 XI2 原始按键会同时上报同一次按压，这个窗口内只触发一次。
constexpr qint64 kActivationDedupMs = 250;
// 原始按键先等这么久：被动 grab 正常工作时，对应 KeyPress 会先到并取消兜底。
constexpr int kRawFallbackDelayMs = 80;

// 查询某个 KeySym 当前挂在哪个修饰键位上，返回 0 表示没有映射。
unsigned int maskForKeySym(Display *display, KeySym keysym)
{
    const KeyCode keycode = XKeysymToKeycode(display, keysym);
    if (keycode == 0)
        return 0;

    XModifierKeymap *mapping = XGetModifierMapping(display);
    if (!mapping)
        return 0;

    unsigned int mask = 0;
    for (int modifier = 0; modifier < 8 && mask == 0; ++modifier) {
        for (int i = 0; i < mapping->max_keypermod; ++i) {
            if (mapping->modifiermap[modifier * mapping->max_keypermod + i] == keycode) {
                mask = 1u << modifier;
                break;
            }
        }
    }
    XFreeModifiermap(mapping);
    return mask;
}

unsigned int maskForFirstMapped(Display *display, std::initializer_list<KeySym> keysyms)
{
    for (const KeySym keysym : keysyms) {
        const unsigned int mask = maskForKeySym(display, keysym);
        if (mask != 0)
            return mask;
    }
    return 0;
}

// 从当前修饰键映射推导 X 掩码。布局/输入法切换后 Mod1、Mod4 的归属可能变化，
// 沿用注册时的旧值会让 grab 还在、但真实按键对不上，表现为热键「失效」。
unsigned int xModifiers(Display *display, Qt::KeyboardModifiers modifiers)
{
    unsigned int result = 0;

    if (modifiers & Qt::ShiftModifier) {
        const unsigned int mask = maskForFirstMapped(display, {XK_Shift_L, XK_Shift_R});
        result |= mask != 0 ? mask : ShiftMask;
    }
    if (modifiers & Qt::ControlModifier) {
        const unsigned int mask = maskForFirstMapped(display, {XK_Control_L, XK_Control_R});
        result |= mask != 0 ? mask : ControlMask;
    }
    if (modifiers & Qt::AltModifier) {
        unsigned int mask = maskForFirstMapped(display, {XK_Alt_L, XK_Alt_R});
        if (mask == 0)
            mask = maskForFirstMapped(display, {XK_Meta_L, XK_Meta_R});
        result |= mask != 0 ? mask : Mod1Mask;
    }
    if (modifiers & Qt::MetaModifier) {
        unsigned int mask = maskForFirstMapped(display, {XK_Super_L, XK_Super_R});
        if (mask == 0)
            mask = maskForFirstMapped(display, {XK_Hyper_L, XK_Hyper_R});
        if (mask == 0)
            mask = maskForFirstMapped(display, {XK_Meta_L, XK_Meta_R});
        result |= mask != 0 ? mask : Mod4Mask;
    }

    return result;
}

// CapsLock、NumLock 的修饰位不固定，按当前映射推导后把 4 种组合一起抓取。
struct LockMasks
{
    unsigned int values[4];
};

LockMasks lockMasks(Display *display)
{
    const unsigned int caps = maskForKeySym(display, XK_Caps_Lock);
    const unsigned int num = maskForKeySym(display, XK_Num_Lock);
    return {{0u, caps, num, caps | num}};
}

} // namespace

std::unique_ptr<X11Hotkey> X11Hotkey::create(QObject *parent)
{
    if (!qApp->nativeInterface<QNativeInterface::QX11Application>())
        return nullptr;

    _XDisplay *display = XOpenDisplay(nullptr);
    if (!display)
        return nullptr;

    std::unique_ptr<X11Hotkey> hotkey(new X11Hotkey(display, parent));
    if (!hotkey->initialize()) {
        XCloseDisplay(display);
        return nullptr;
    }
    return hotkey;
}

X11Hotkey::X11Hotkey(_XDisplay *display, QObject *parent)
    : QObject(parent)
    , m_display(display)
{
}

X11Hotkey::~X11Hotkey()
{
    if (!m_display)
        return;

    release();
    if (m_notifier) {
        m_notifier->setEnabled(false);
        delete m_notifier;
        m_notifier = nullptr;
    }
    XCloseDisplay(m_display);
    m_display = nullptr;
}

bool X11Hotkey::initialize()
{
    // 使用独立的 Xlib 连接：grab 与原始按键事件都在自己的事件循环里处理，
    // 不依赖 Qt 的 xcb 事件流。passive grab 只有挂在 root 上才是全局的。
    m_root = DefaultRootWindow(m_display);

    // 原始按键通道与被动 grab 互为兜底；XInput2 不可用时只保留被动 grab。
    if (m_xiOpcode < 0)
        setupRawEvents();

    m_notifier = new QSocketNotifier(ConnectionNumber(m_display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &X11Hotkey::pumpEvents);

    XFlush(m_display);
    return true;
}

bool X11Hotkey::apply(const HotkeySpec &spec, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (!m_display || m_root == 0)
        return fail(QStringLiteral("X11 连接不可用，无法注册全局快捷键"));

    const quint32 keysym = x11KeysymForQtKey(spec.key);
    if (keysym == 0)
        return fail(QStringLiteral("按键「%1」不支持作为全局快捷键").arg(spec.toString()));

    const KeyCode keycode = XKeysymToKeycode(m_display, keysym);
    if (keycode == 0)
        return fail(QStringLiteral("当前键盘布局中找不到按键「%1」").arg(spec.toString()));

    const unsigned int baseModifiers = xModifiers(m_display, spec.modifiers);

    const unsigned int previousKeycode = m_keycode;
    const unsigned int previousBase = m_baseModifiers;
    const HotkeySpec previousSpec = m_spec;
    const bool previousActive = m_active;

    ungrabAll();
    m_active = false;
    m_rawPending = false;
    if (m_rawTimer)
        m_rawTimer->stop();

    if (!installGrab(keycode, baseModifiers)) {
        // 新键全部被占用：尽力恢复旧键，避免用户失去已有快捷键。
        m_keycode = previousKeycode;
        m_baseModifiers = previousBase;
        m_spec = previousSpec;
        if (previousActive && previousKeycode != 0 && installGrab(previousKeycode, previousBase))
            m_active = true;
        return fail(QStringLiteral("快捷键「%1」已被其他程序占用").arg(spec.toString()));
    }

    m_keycode = keycode;
    m_baseModifiers = baseModifiers;
    m_spec = spec;
    m_active = true;
    m_retryCount = 0;
    if (m_retryTimer)
        m_retryTimer->stop();

    XFlush(m_display);
    if (error)
        error->clear();
    return true;
}

void X11Hotkey::release()
{
    m_active = false;
    m_retryCount = 0;
    m_rawPending = false;
    if (m_rawTimer)
        m_rawTimer->stop();
    if (m_retryTimer)
        m_retryTimer->stop();
    ungrabAll();
}

bool X11Hotkey::installGrab(unsigned int keycode, unsigned int modifiers)
{
    const LockMasks locks = lockMasks(m_display);
    g_grabDenied = false;
    XErrorHandler previousHandler = XSetErrorHandler(grabErrorHandler);
    for (const unsigned int lockMask : locks.values) {
        XGrabKey(m_display, static_cast<int>(keycode), modifiers | lockMask, m_root, False,
                 GrabModeAsync, GrabModeAsync);
    }
    XSync(m_display, False);
    XSetErrorHandler(previousHandler);

    if (g_grabDenied) {
        for (const unsigned int lockMask : locks.values)
            XUngrabKey(m_display, static_cast<int>(keycode), modifiers | lockMask, m_root);
        XFlush(m_display);
        m_activeMaskCount = 0;
        return false;
    }

    // 记录实际抓取的完整掩码，释放时按原样松开，避免映射变化后漏掉旧 grab。
    for (int i = 0; i < 4; ++i)
        m_activeMasks[i] = modifiers | locks.values[i];
    m_activeMaskCount = 4;
    return true;
}

void X11Hotkey::ungrabAll()
{
    if (!m_display || m_keycode == 0)
        return;

    for (int i = 0; i < m_activeMaskCount; ++i)
        XUngrabKey(m_display, static_cast<int>(m_keycode), m_activeMasks[i], m_root);
    m_activeMaskCount = 0;
    XFlush(m_display);
}

void X11Hotkey::pumpEvents()
{
    if (!m_display || m_pumping)
        return;

    m_pumping = true;
    for (;;) {
        bool mappingChanged = false;
        // QueuedAfterReading 在队列为空时从 socket 非阻塞读取，
        // 不依赖调用方先把事件读进队列。
        while (XEventsQueued(m_display, QueuedAfterReading) > 0) {
            XEvent event;
            XNextEvent(m_display, &event);
            if (event.type == KeyPress) {
                // 被动 grab 到了：同一次按压不需要再走原始通道兜底。
                m_rawPending = false;
                if (m_rawTimer)
                    m_rawTimer->stop();
                if (m_active && claimActivation())
                    emit activated();
            } else if (event.type == GenericEvent && m_xiOpcode >= 0 &&
                       event.xcookie.extension == m_xiOpcode) {
                if (XGetEventData(m_display, &event.xcookie)) {
                    if (event.xcookie.evtype == XI_RawKeyPress) {
                        const auto *raw = static_cast<const XIRawEvent *>(event.xcookie.data);
                        handleRawKeyPress(static_cast<unsigned int>(raw->detail));
                    }
                    XFreeEventData(m_display, &event.xcookie);
                }
            } else if (event.type == MappingNotify) {
                XRefreshKeyboardMapping(&event.xmapping);
                if (event.xmapping.request != MappingPointer)
                    mappingChanged = true;
            }
        }

        if (!mappingChanged || !m_active)
            break;

        // 重新注册会调用 XSync，期间到达的事件可能已进入 Xlib 队列而不再触发
        // QSocketNotifier，因此注册完再排空一次队列。
        reapplyGrab();
    }
    m_pumping = false;
}

void X11Hotkey::reapplyGrab()
{
    if (!m_display || !m_active || m_keycode == 0)
        return;

    // 映射变化后旧 keycode 可能失效，按当前布局重新解析。
    const quint32 keysym = x11KeysymForQtKey(m_spec.key);
    if (keysym == 0)
        return;
    const KeyCode keycode = XKeysymToKeycode(m_display, keysym);
    if (keycode == 0)
        return; // 当前布局里没有这个键，等下一次映射变化再处理。

    const unsigned int modifiers = xModifiers(m_display, m_spec.modifiers);

    // 旧 grab 可能挂在已经失效的 keycode/修饰位上，先释放避免残留。
    ungrabAll();

    if (installGrab(keycode, modifiers)) {
        m_keycode = keycode;
        m_baseModifiers = modifiers;
        m_retryCount = 0;
        if (m_retryTimer)
            m_retryTimer->stop();
        return;
    }

    // 一般是别的程序临时占用了同一组合：保留最新键位，稍后自动重试。
    m_keycode = keycode;
    m_baseModifiers = modifiers;
    scheduleRetry();
}

void X11Hotkey::scheduleRetry()
{
    if (!m_active || m_retryCount >= kMaxGrabRetries)
        return;

    if (!m_retryTimer) {
        m_retryTimer = new QTimer(this);
        m_retryTimer->setSingleShot(true);
        connect(m_retryTimer, &QTimer::timeout, this, [this] {
            ++m_retryCount;
            reapplyGrab();
        });
    }
    m_retryTimer->start(kGrabRetryIntervalMs);
}

bool X11Hotkey::setupRawEvents()
{
    int eventBase = 0;
    int errorBase = 0;
    if (!XQueryExtension(m_display, "XInputExtension", &m_xiOpcode, &eventBase, &errorBase)) {
        m_xiOpcode = -1;
        return false;
    }

    int major = 2;
    int minor = 0;
    if (XIQueryVersion(m_display, &major, &minor) != Success) {
        m_xiOpcode = -1;
        return false;
    }

    unsigned char mask[XIMaskLen(XI_LASTEVENT)] = {};
    XISetMask(mask, XI_RawKeyPress);
    XIEventMask eventMask;
    eventMask.deviceid = XIAllMasterDevices;
    eventMask.mask_len = sizeof(mask);
    eventMask.mask = mask;
    if (XISelectEvents(m_display, m_root, &eventMask, 1) != Success) {
        m_xiOpcode = -1;
        return false;
    }
    XFlush(m_display);
    return true;
}

void X11Hotkey::handleRawKeyPress(unsigned int keycode)
{
    if (!m_active || m_keycode == 0)
        return;
    if (keycode != m_keycode)
        return;

    // 原始事件不带修饰位，向服务器查询当前键盘状态。
    Window rootRet = None;
    Window childRet = None;
    int rootX = 0;
    int rootY = 0;
    int winX = 0;
    int winY = 0;
    unsigned int state = 0;
    if (!XQueryPointer(m_display, m_root, &rootRet, &childRet, &rootX, &rootY, &winX, &winY,
                       &state)) {
        return;
    }

    // 只比对 Shift/Ctrl/Alt/Super，忽略 CapsLock/NumLock 与其他扩展修饰位。
    const unsigned int expected = xModifiers(m_display, m_spec.modifiers);
    const unsigned int watched =
        xModifiers(m_display, Qt::ShiftModifier) | xModifiers(m_display, Qt::ControlModifier) |
        xModifiers(m_display, Qt::AltModifier) | xModifiers(m_display, Qt::MetaModifier);
    if ((state & watched) != expected)
        return;

    scheduleRawActivation();
}

void X11Hotkey::scheduleRawActivation()
{
    // 按住不放时原始事件会连续上报；上一个触发还在去重窗口内就不再安排。
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastActivationMs > 0 && now - m_lastActivationMs < kActivationDedupMs)
        return;
    if (m_rawPending)
        return;

    if (!m_rawTimer) {
        m_rawTimer = new QTimer(this);
        m_rawTimer->setSingleShot(true);
        connect(m_rawTimer, &QTimer::timeout, this, [this] {
            if (!m_rawPending)
                return;
            m_rawPending = false;
            if (m_active && claimActivation())
                emit activated();
        });
    }
    m_rawPending = true;
    m_rawTimer->start(kRawFallbackDelayMs);
}

bool X11Hotkey::claimActivation()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_lastActivationMs > 0 && now - m_lastActivationMs < kActivationDedupMs)
        return false;
    m_lastActivationMs = now;
    return true;
}
