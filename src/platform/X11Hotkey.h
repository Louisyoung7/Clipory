#pragma once

#include <QObject>
#include <QString>

#include <memory>

#include "platform/HotkeySpec.h"

class QSocketNotifier;
class QTimer;
struct _XDisplay;

// 基于 X11 的全局快捷键，双通道触发：
// 通道一 XGrabKey：正常触发，也用于发现组合键冲突；
// 通道二 XInput2 原始按键：其他客户端主动 XGrabKeyboard 时被动 grab 收不到按键，原始事件仍能上报。
// 仅 X11 可用；Wayland 下不工作（见 archive/PLAN.md 已知限制）。
class X11Hotkey : public QObject
{
    Q_OBJECT

public:
    static std::unique_ptr<X11Hotkey> create(QObject *parent = nullptr);
    ~X11Hotkey() override;

    // 先释放旧键再注册新键；新键被占用时尽力恢复旧键并返回 false。
    bool apply(const HotkeySpec &spec, QString *error = nullptr);
    // 临时释放 grab（例如打开设置对话框录制快捷键时），保留当前 spec。
    void release();
    bool isActive() const { return m_active; }
    HotkeySpec currentSpec() const { return m_spec; }

signals:
    void activated();

private:
    explicit X11Hotkey(_XDisplay *display, QObject *parent);

    bool initialize();
    // 按完整掩码抓取 4 种锁定位组合；失败时回滚本次 grab。
    bool installGrab(unsigned int keycode, unsigned int modifiers);
    // 按注册时记录的掩码释放，避免映射变化后留下收不到按键的残留 grab。
    void ungrabAll();
    // 排空 X 事件队列：处理按键、原始按键与映射变化。
    void pumpEvents();
    // 键盘映射变化后按当前布局重新推导 keycode 与修饰位并重新注册。
    void reapplyGrab();
    // 重新注册失败时稍后自动重试，避免热键一直失效到用户手动打开设置界面。
    void scheduleRetry();
    // 选择 XI2 原始按键事件：不受 grab 与焦点影响。
    bool setupRawEvents();
    void handleRawKeyPress(unsigned int keycode);
    // 原始按键先等一个短窗口：若被动 grab 随后送达同一次按压，就取消兜底触发。
    void scheduleRawActivation();
    // 同一次按压会被两条通道各上报一次，这个窗口内只触发一次。
    bool claimActivation();

    _XDisplay *m_display = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    QTimer *m_retryTimer = nullptr;
    QTimer *m_rawTimer = nullptr;
    unsigned long m_root = 0;
    int m_xiOpcode = -1;
    qint64 m_lastActivationMs = 0;
    bool m_rawPending = false;
    HotkeySpec m_spec;
    unsigned int m_keycode = 0;
    unsigned int m_baseModifiers = 0;
    unsigned int m_activeMasks[4] = {0, 0, 0, 0};
    int m_activeMaskCount = 0;
    int m_retryCount = 0;
    bool m_active = false;
    bool m_pumping = false;
};
