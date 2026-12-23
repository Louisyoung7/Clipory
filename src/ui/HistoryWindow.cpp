#include "ui/HistoryWindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QButtonGroup>
#include <QCursor>
#include <QDateTime>
#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QShowEvent>
#include <QStackedLayout>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "core/Store.h"
#include "ui/HistoryItemDelegate.h"
#include "ui/Theme.h"

namespace {
// 用当前主题的次要文字色画搜索图标，避免依赖可能缺失的 symbolic 主题图标。
QIcon makeSearchIcon(const QColor &color)
{
    constexpr int kSize = 16;
    QPixmap pixmap(kSize, kSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(color);
    pen.setWidthF(1.6);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QRectF(3.5, 3.5, 8.0, 8.0));
    painter.drawLine(QPointF(10.4, 10.4), QPointF(13.2, 13.2));
    painter.end();

    return QIcon(pixmap);
}

constexpr int kShadowMargin = 16;
constexpr int kCollapsedTextChars = 120;
constexpr int kExpandedTextChars = 2000;
// 显示后的短暂窗口期内忽略失活：WM 拿到焦点前会先报告一次“未激活”，
// 直接响应会把刚弹出的面板立刻关掉。
constexpr qint64 kAutoHideGraceMs = 200;
} // namespace

HistoryWindow::HistoryWindow(Store &store, QWidget *parent)
    : QWidget(parent)
    , m_store(store)
{
    setWindowTitle(tr("剪贴板历史"));
    // 不能再用 Qt::Popup：override-redirect 窗口拿不到键盘焦点（activateWindow() 无效，
    // 搜索框无法直接输入），且被外部关闭后 Qt 会保留错误可见性，导致 show() 不再映射窗口。
    // 改为受 WM 管理的无边框置顶工具窗，失焦隐藏由 maybeAutoHide() 自己实现。
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(520 + kShadowMargin * 2, 480 + kShadowMargin * 2);
    setMinimumSize(420 + kShadowMargin * 2, 340 + kShadowMargin * 2);

    // 圆角与阴影都画在内部容器上，顶层窗口保持透明。
    m_panel = new QFrame(this);
    m_panel->setObjectName(QStringLiteral("panel"));
    auto *shadow = new QGraphicsDropShadowEffect(m_panel);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 6);
    shadow->setColor(Theme::colors().shadow);
    m_panel->setGraphicsEffect(shadow);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(kShadowMargin, kShadowMargin, kShadowMargin, kShadowMargin);
    outer->addWidget(m_panel);

    auto *layout = new QVBoxLayout(m_panel);
    layout->setContentsMargins(14, 14, 14, 12);
    layout->setSpacing(12);

    auto *segmented = new QFrame(m_panel);
    segmented->setObjectName(QStringLiteral("segmented"));
    segmented->setFixedHeight(30);
    auto *segLayout = new QHBoxLayout(segmented);
    segLayout->setContentsMargins(2, 2, 2, 2);
    segLayout->setSpacing(2);

    m_historyTab = new QPushButton(tr("历史"), segmented);
    m_historyTab->setObjectName(QStringLiteral("segButton"));
    m_historyTab->setCheckable(true);
    m_historyTab->setChecked(true);
    m_historyTab->setFixedHeight(26);
    m_historyTab->setCursor(Qt::PointingHandCursor);

    m_favoriteTab = new QPushButton(tr("收藏"), segmented);
    m_favoriteTab->setObjectName(QStringLiteral("segButton"));
    m_favoriteTab->setCheckable(true);
    m_favoriteTab->setFixedHeight(26);
    m_favoriteTab->setCursor(Qt::PointingHandCursor);

    segLayout->addWidget(m_historyTab);
    segLayout->addWidget(m_favoriteTab);

    m_search = new QLineEdit(m_panel);
    m_search->setObjectName(QStringLiteral("search"));
    m_search->setPlaceholderText(tr("搜索剪贴板历史…"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedHeight(30);
    m_search->addAction(makeSearchIcon(Theme::colors().textMuted), QLineEdit::LeadingPosition);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(10);
    topRow->addWidget(segmented);
    topRow->addWidget(m_search, 1);
    layout->addLayout(topRow);

    m_list = new QListWidget(m_panel);
    m_list->setObjectName(QStringLiteral("historyList"));
    m_list->setAlternatingRowColors(false);
    m_list->setTextElideMode(Qt::ElideRight);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setSpacing(0);
    m_list->setMouseTracking(true);
    m_list->setUniformItemSizes(false);

    m_delegate = new HistoryItemDelegate(m_list, this);
    m_list->setItemDelegate(m_delegate);

    m_empty = new QLabel(tr("暂无剪贴记录\n复制任意内容后会自动出现在这里"), m_panel);
    m_empty->setObjectName(QStringLiteral("emptyState"));
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setWordWrap(true);

    m_listStack = new QStackedLayout;
    m_listStack->addWidget(m_list);
    m_listStack->addWidget(m_empty);
    layout->addLayout(m_listStack, 1);

    m_summary = new QLabel(m_panel);
    m_summary->setObjectName(QStringLiteral("summary"));
    m_hint = new QLabel(tr("Enter 复制 · Del 删除"), m_panel);
    m_hint->setObjectName(QStringLiteral("hint"));

    auto *footer = new QHBoxLayout;
    footer->addWidget(m_summary);
    footer->addStretch();
    footer->addWidget(m_hint);
    layout->addLayout(footer);

    auto *viewGroup = new QButtonGroup(this);
    viewGroup->setExclusive(true);
    viewGroup->addButton(m_historyTab, 0);
    viewGroup->addButton(m_favoriteTab, 1);
    connect(m_historyTab, &QPushButton::clicked, this, [this] {
        m_favoritesOnly = false;
        m_search->clear();
        refresh();
    });
    connect(m_favoriteTab, &QPushButton::clicked, this, [this] {
        m_favoritesOnly = true;
        m_search->clear();
        refresh();
    });

    connect(m_search, &QLineEdit::textChanged, this, [this] { refresh(false); });
    connect(m_delegate, &HistoryItemDelegate::starToggled, this, &HistoryWindow::toggleStar);

    connect(m_list, &QListWidget::itemClicked, this, &HistoryWindow::toggleTextExpansion);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &HistoryWindow::activateCurrent);
    connect(m_list, &QListWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QListWidgetItem *item = m_list->itemAt(pos);
        if (!item)
            return;
        m_list->setCurrentItem(item);

        QMenu menu(this);
        QAction *copyAction = menu.addAction(tr("复制"));
        QAction *deleteAction = menu.addAction(tr("删除"));
        // 菜单自身是弹窗，弹出期间面板会短暂失活，不能当作“点击外部”处理。
        m_autoHideSuppressed = true;
        QAction *chosen = menu.exec(m_list->viewport()->mapToGlobal(pos));
        m_autoHideSuppressed = false;
        if (chosen == copyAction) {
            activateCurrent();
        } else if (chosen == deleteAction) {
            deleteCurrent();
        } else {
            // 菜单取消后重新夺回激活，避免面板处于“可见但失活”的半开状态。
            raise();
            activateWindow();
        }
    });

    m_search->installEventFilter(this);
    m_list->installEventFilter(this);

    refresh();
}

const Entry *HistoryWindow::entryById(qint64 id) const
{
    for (const Entry &entry : m_entries) {
        if (entry.id == id)
            return &entry;
    }
    return nullptr;
}

void HistoryWindow::toggleTextExpansion(QListWidgetItem *item)
{
    if (!item)
        return;

    const qint64 id = item->data(HistoryItemRole::Id).toLongLong();
    const Entry *entry = entryById(id);
    if (!entry || entry->kind != ClipKind::Text)
        return;
    if (entry->text.simplified().size() <= kCollapsedTextChars)
        return;

    const bool expanded = !item->data(HistoryItemRole::Expanded).toBool();
    if (expanded) {
        for (int row = 0; row < m_list->count(); ++row) {
            QListWidgetItem *other = m_list->item(row);
            if (other != item && other->data(HistoryItemRole::Expanded).toBool())
                other->setData(HistoryItemRole::Expanded, false);
        }
    }

    item->setData(HistoryItemRole::Expanded, expanded);
    m_expandedId = expanded ? id : -1;
    m_list->doItemsLayout();
    m_list->scrollToItem(item, QAbstractItemView::EnsureVisible);
}

QPixmap HistoryWindow::thumbnail(const Entry &entry)
{
    const auto cached = m_thumbCache.constFind(entry.hash);
    if (cached != m_thumbCache.constEnd())
        return cached.value();

    QPixmap pixmap(m_store.blobStore().thumbnailPath(entry.hash));
    m_thumbCache.insert(entry.hash, pixmap);
    return pixmap;
}

void HistoryWindow::refresh(bool preserveSelection)
{
    const QString query = m_search ? m_search->text() : QString();
    m_favoriteMap = m_store.favoriteMap();
    m_entries = m_store.search(query, m_favoritesOnly ? Store::kDefaultFolderId : -1);
    m_expandedId = -1;

    // 收藏切换等局部更新后刷新，保留当前选中项和滚动位置，避免列表跳回顶部。
    const qint64 selectedId = preserveSelection && m_list && m_list->currentItem()
                                  ? m_list->currentItem()->data(HistoryItemRole::Id).toLongLong()
                                  : -1;
    const int scrollTop = preserveSelection && m_list ? m_list->verticalScrollBar()->value() : 0;

    m_list->clear();
    for (const Entry &entry : m_entries) {
        QString tag;
        QString content;
        switch (entry.kind) {
        case ClipKind::Image:
            tag = tr("图片");
            content = tr("%1 × %2").arg(entry.width).arg(entry.height);
            break;
        case ClipKind::Files: {
            tag = tr("文件");
            const QStringList paths = entry.text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            content = paths.join(QStringLiteral(" · "));
            break;
        }
        case ClipKind::Text:
            tag = tr("文本");
            content = entry.text.simplified();
            break;
        }

        content = content.left(kExpandedTextChars);
        if (content.isEmpty())
            content = tr("(空)");

        auto *item = new QListWidgetItem(content);
        item->setData(HistoryItemRole::Id, entry.id);
        item->setData(HistoryItemRole::Favorite, m_favoriteMap.contains(entry.id));
        item->setData(HistoryItemRole::Time, QDateTime::fromMSecsSinceEpoch(entry.createdAt)
                                                 .toString(QStringLiteral("MM-dd HH:mm")));
        item->setData(HistoryItemRole::Tag, tag);
        item->setData(HistoryItemRole::Content, content);
        item->setData(HistoryItemRole::Expanded, false);

        if (entry.kind == ClipKind::Image) {
            const QPixmap pixmap = thumbnail(entry);
            if (!pixmap.isNull())
                item->setIcon(QIcon(pixmap));
        }

        m_list->addItem(item);
    }

    int restoredRow = -1;
    if (selectedId >= 0) {
        for (int row = 0; row < m_list->count(); ++row) {
            if (m_list->item(row)->data(HistoryItemRole::Id).toLongLong() == selectedId) {
                restoredRow = row;
                break;
            }
        }
    }
    if (restoredRow >= 0)
        m_list->setCurrentRow(restoredRow);
    else if (m_list->count() > 0)
        m_list->setCurrentRow(0);
    m_list->verticalScrollBar()->setValue(scrollTop);

    m_summary->setText(tr("共 %1 条").arg(m_entries.size()));
    m_listStack->setCurrentWidget(m_entries.isEmpty() ? m_empty : static_cast<QWidget *>(m_list));
}

void HistoryWindow::showPanel()
{
    m_search->clear();
    refresh();

    const QPoint cursor = QCursor::pos();
    const QScreen *screen = QGuiApplication::screenAt(cursor);
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (screen) {
        const QRect available = screen->availableGeometry();
        const int maxX = qMax(available.left(), available.right() - width() + 1);
        const int maxY = qMax(available.top(), available.bottom() - height() + 1);
        // 纵向让面板底边贴住光标下方：窗口底部留白（kShadowMargin）包含光标位置，
        // 唤起后原地滚轮仍落在本窗口上，由 wheelEvent 转发给列表；
        // 若仍把窗口放在光标上方并留 kShadowMargin 间隙，光标会落在窗口外，
        // 滚轮事件会送给后面的窗口，面板看起来完全滚不动。
        const QPoint pos(qBound(available.left(), cursor.x() - width() / 2, maxX),
                         qBound(available.top(), cursor.y() - height() + kShadowMargin, maxY));
        move(pos);
    }

    // 兜底：先复位再显示。任何残留的可见状态都会让下一次 show() 变成空操作。
    if (isVisible())
        hide();

    show();
    raise();
    activateWindow();
    m_search->setFocus();
}

void HistoryWindow::hidePanel()
{
    if (isVisible())
        hide();
    m_panelShown = false;
}

void HistoryWindow::togglePanel()
{
    if (m_panelShown)
        hidePanel();
    else
        showPanel();
}

bool HistoryWindow::eventFilter(QObject *watched, QEvent *event)
{
    // 搜索框等控件不消费滚轮，但事件不会自动传给列表，这里直接转发。
    if (watched == m_search && event->type() == QEvent::Wheel) {
        forwardWheelToHistory(static_cast<QWheelEvent *>(event));
        return true;
    }

    if ((watched != m_search && watched != m_list) || event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(watched, event);

    auto *keyEvent = static_cast<QKeyEvent *>(event);
    switch (keyEvent->key()) {
    case Qt::Key_Up:
    case Qt::Key_Down: {
        if (m_list->count() == 0)
            return true;
        int row = m_list->currentRow();
        if (row < 0)
            row = 0;
        row += (keyEvent->key() == Qt::Key_Up) ? -1 : 1;
        m_list->setCurrentRow(qBound(0, row, m_list->count() - 1));
        return true;
    }
    case Qt::Key_Return:
    case Qt::Key_Enter:
        activateCurrent();
        return true;
    case Qt::Key_Delete:
        deleteCurrent();
        return true;
    case Qt::Key_Escape:
        hidePanel();
        return true;
    default:
        break;
    }

    return QWidget::eventFilter(watched, event);
}

void HistoryWindow::changeEvent(QEvent *event)
{
    // 取代 Qt::Popup 的“点面板外部自动关闭”：面板已显示且失去激活时才收起来。
    if (event->type() == QEvent::ActivationChange && m_panelShown && !isActiveWindow())
        maybeAutoHide();
    QWidget::changeEvent(event);
}

void HistoryWindow::maybeAutoHide()
{
    if (!m_panelShown || m_autoHideSuppressed)
        return;
    if (QDateTime::currentMSecsSinceEpoch() - m_shownAt < kAutoHideGraceMs)
        return;

    // 延后一拍再复查：WM 的焦点转移与弹窗（菜单）关闭都在同一轮事件里，
    // 立即判断容易误关。
    QTimer::singleShot(0, this, [this] {
        if (!m_panelShown || m_autoHideSuppressed)
            return;
        if (isActiveWindow() || QApplication::activePopupWidget())
            return;
        hidePanel();
    });
}

void HistoryWindow::showEvent(QShowEvent *event)
{
    m_panelShown = true;
    m_shownAt = QDateTime::currentMSecsSinceEpoch();
    QWidget::showEvent(event);

    // WM 的激活有时滞后于 show()，再补一次焦点，保证唤起后能直接打字。
    QTimer::singleShot(0, this, [this] {
        if (m_panelShown)
            m_search->setFocus();
    });
}

void HistoryWindow::hideEvent(QHideEvent *event)
{
    m_panelShown = false;
    QWidget::hideEvent(event);
}

void HistoryWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hidePanel();
        return;
    }
    QWidget::keyPressEvent(event);
}

void HistoryWindow::wheelEvent(QWheelEvent *event)
{
    // 光标落在面板的留白、标签等非列表区域时，滚轮事件会冒泡到这里；
    // 统一转发给列表视口，保证光标在面板任意位置都能滚动历史记录。
    forwardWheelToHistory(event);
}

void HistoryWindow::forwardWheelToHistory(QWheelEvent *event)
{
    if (m_listStack->currentWidget() != m_list) {
        event->ignore();
        return;
    }
    QCoreApplication::sendEvent(m_list->viewport(), event);
    event->accept();
}

void HistoryWindow::activateCurrent()
{
    // 星星点击后紧跟着的双击信号不该触发复制；用时间窗覆盖事件顺序的不确定性。
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_lastStarClickAt;
    if (m_lastStarClickAt > 0 && elapsed >= 0 && elapsed < 600)
        return;

    QListWidgetItem *item = m_list->currentItem();
    if (!item)
        return;

    emit entryActivated(item->data(HistoryItemRole::Id).toLongLong());
    hidePanel();
}

void HistoryWindow::deleteCurrent()
{
    QListWidgetItem *item = m_list->currentItem();
    if (!item)
        return;

    const qint64 id = item->data(HistoryItemRole::Id).toLongLong();
    m_store.removeEntry(id);
    refresh();
}

void HistoryWindow::toggleStar(qint64 entryId)
{
    m_lastStarClickAt = QDateTime::currentMSecsSinceEpoch();

    const bool wasFavorite = m_favoriteMap.contains(entryId);
    m_store.setMembership(entryId, Store::kDefaultFolderId, !wasFavorite);

    // 以数据库为准重建列表，保证星星状态与 m_favoriteMap 始终一致。
    refresh();
}
