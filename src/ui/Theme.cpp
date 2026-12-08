#include "ui/Theme.h"

#include <QApplication>
#include <QEvent>
#include <QObject>
#include <QPalette>
#include <QTimer>

namespace {

Theme::Colors makeColors(bool dark)
{
    Theme::Colors c;
    if (dark) {
        c.window = QColor(QStringLiteral("#242424"));
        c.panel = QColor(QStringLiteral("#1e1e1e"));
        c.card = QColor(QStringLiteral("#2c2c2c"));
        c.cardHover = QColor(QStringLiteral("#383838"));
        c.cardSelected = QColor(QStringLiteral("#1c3550"));
        c.segmentActive = QColor(QStringLiteral("#3a3a3a"));
        c.text = QColor(QStringLiteral("#f5f5f5"));
        c.textMuted = QColor(QStringLiteral("#a9a9ae"));
        c.border = QColor(255, 255, 255, 33);
        c.accent = QColor(QStringLiteral("#62a0ea"));
        c.accentText = QColor(QStringLiteral("#afcfef"));
        c.searchBg = QColor(QStringLiteral("#333336"));
        c.tagBg = QColor(QStringLiteral("#3a3a3d"));
        c.favorite = QColor(QStringLiteral("#f5b93e"));
        c.shadow = QColor(0, 0, 0, 150);
        return c;
    }

    c.window = QColor(QStringLiteral("#f6f5f4"));
    c.panel = QColor(QStringLiteral("#fcfcfd"));
    c.card = QColor(QStringLiteral("#f4f5f7"));
    c.cardHover = QColor(QStringLiteral("#eceef1"));
    c.cardSelected = QColor(QStringLiteral("#e7f0fc"));
    c.segmentActive = QColor(QStringLiteral("#ffffff"));
    c.text = QColor(QStringLiteral("#1d1d20"));
    c.textMuted = QColor(QStringLiteral("#5f6368"));
    c.border = QColor(0, 0, 0, 30);
    c.accent = QColor(QStringLiteral("#3584e4"));
    c.accentText = QColor(QStringLiteral("#0b57a4"));
    c.searchBg = QColor(QStringLiteral("#eff1f3"));
    c.tagBg = QColor(QStringLiteral("#e8eaed"));
    c.favorite = QColor(QStringLiteral("#efaa17"));
    c.shadow = QColor(0, 0, 0, 70);
    return c;
}

bool g_dark = false;
Theme::Colors g_colors = makeColors(false);

QString hex(const QColor &color)
{
    return color.name(QColor::HexRgb);
}

QString rgba(const QColor &color)
{
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(color.alpha());
}

QString buildStyleSheet()
{
    const Theme::Colors &c = g_colors;

    QString css = QStringLiteral(R"QSS(
QDialog, QMessageBox { background: %WINDOW%; }
QLabel { color: %TEXT%; background: transparent; }
QCheckBox, QGroupBox, QComboBox, QSpinBox { color: %TEXT%; }

QLabel[hint="true"], QLabel#summary, QLabel#hint, QLabel#emptyState {
    color: %TEXT_MUTED%;
    font-size: 12px;
}

QFrame#panel {
    background: %PANEL%;
    border: 1px solid %BORDER%;
    border-radius: 12px;
}

QFrame#segmented {
    background: %SEARCH_BG%;
    border: none;
    border-radius: 13px;
}
QPushButton#segButton {
    background: transparent;
    border: none;
    border-radius: 11px;
    padding: 2px 12px;
    color: %TEXT_MUTED%;
    font-weight: 500;
}
QPushButton#segButton:hover { color: %TEXT%; }
QPushButton#segButton:checked {
    background: %SEGMENT_ACTIVE%;
    color: %ACCENT_TEXT%;
}

QLineEdit, QSpinBox, QComboBox {
    background: %SEARCH_BG%;
    border: 1px solid %BORDER%;
    border-radius: 6px;
    padding: 4px 8px;
    selection-background-color: %ACCENT%;
    selection-color: #ffffff;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: %ACCENT%; }
QLineEdit#search {
    background: %SEARCH_BG%;
    border: 1px solid transparent;
    border-radius: 8px;
    padding: 4px 10px;
}
QLineEdit#search:focus { border-color: %ACCENT%; }

QKeySequenceEdit {
    background: %SEARCH_BG%;
    border: 1px solid %BORDER%;
    border-radius: 6px;
}
QKeySequenceEdit QLineEdit {
    background: transparent;
    border: none;
    padding: 4px 8px;
}

QComboBox QAbstractItemView {
    background: %PANEL%;
    border: 1px solid %BORDER%;
    border-radius: 6px;
    selection-background-color: %CARD_SELECTED%;
    selection-color: %TEXT%;
    outline: none;
}

QPushButton {
    background: %SEARCH_BG%;
    color: %TEXT%;
    border: 1px solid %BORDER%;
    border-radius: 6px;
    padding: 5px 14px;
    min-height: 20px;
}
QPushButton:hover { background: %CARD_HOVER%; }
QPushButton:pressed { background: %CARD_SELECTED%; }
QPushButton:disabled { color: %TEXT_MUTED%; }
QPushButton#primaryButton {
    background: %ACCENT%;
    color: #ffffff;
    border: 1px solid %ACCENT%;
}
QPushButton#primaryButton:hover { background: %ACCENT_HOVER%; }
QPushButton#primaryButton:pressed { background: %ACCENT_PRESSED%; }
QPushButton#primaryButton:disabled {
    background: %CARD%;
    color: %TEXT_MUTED%;
    border-color: %BORDER%;
}

QGroupBox {
    background: %PANEL%;
    border: 1px solid %BORDER%;
    border-radius: 10px;
    margin-top: 14px;
    padding: 14px 12px 12px 12px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 12px;
    padding: 0 4px;
    color: %TEXT_MUTED%;
}

QListWidget { background: transparent; border: none; outline: none; }
QListWidget::item { background: transparent; border: none; padding: 0; }

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background: %BORDER%;
    border-radius: 4px;
    min-height: 24px;
}
QScrollBar::handle:vertical:hover { background: %TEXT_MUTED%; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }

QMenu {
    background: %PANEL%;
    border: 1px solid %BORDER%;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item {
    padding: 6px 24px 6px 30px;
    border-radius: 5px;
    color: %TEXT%;
}
QMenu::item:selected { background: %CARD_SELECTED%; color: %TEXT%; }
QMenu::item:disabled { color: %TEXT_MUTED%; }
QMenu::separator { height: 1px; background: %BORDER%; margin: 4px 8px; }

QToolTip {
    background: %PANEL%;
    color: %TEXT%;
    border: 1px solid %BORDER%;
    padding: 4px 6px;
}
)QSS");

    css.replace(QStringLiteral("%WINDOW%"), hex(c.window));
    css.replace(QStringLiteral("%PANEL%"), hex(c.panel));
    css.replace(QStringLiteral("%CARD%"), hex(c.card));
    css.replace(QStringLiteral("%CARD_HOVER%"), hex(c.cardHover));
    css.replace(QStringLiteral("%CARD_SELECTED%"), hex(c.cardSelected));
    css.replace(QStringLiteral("%SEGMENT_ACTIVE%"), hex(c.segmentActive));
    css.replace(QStringLiteral("%TEXT%"), hex(c.text));
    css.replace(QStringLiteral("%TEXT_MUTED%"), hex(c.textMuted));
    css.replace(QStringLiteral("%BORDER%"), rgba(c.border));
    css.replace(QStringLiteral("%ACCENT%"), hex(c.accent));
    css.replace(QStringLiteral("%ACCENT_HOVER%"), hex(c.accent.lighter(112)));
    css.replace(QStringLiteral("%ACCENT_PRESSED%"), hex(c.accent.darker(112)));
    css.replace(QStringLiteral("%ACCENT_TEXT%"), hex(c.accentText));
    css.replace(QStringLiteral("%SEARCH_BG%"), hex(c.searchBg));
    return css;
}

// 系统切换深浅色时调色板会变化，需要重新生成 QSS。
class PaletteWatcher : public QObject
{
protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ApplicationPaletteChange) {
            QTimer::singleShot(0, qApp, [] {
                if (qApp)
                    Theme::install(*qApp);
            });
        }
        return QObject::eventFilter(watched, event);
    }
};

} // namespace

namespace Theme {

bool isDark()
{
    return g_dark;
}

const Colors &colors()
{
    return g_colors;
}

void install(QApplication &app)
{
    g_dark = app.palette().color(QPalette::Window).lightness() < 128;
    g_colors = makeColors(g_dark);
    app.setStyleSheet(buildStyleSheet());

    static bool watching = false;
    if (!watching) {
        watching = true;
        auto *watcher = new PaletteWatcher;
        watcher->setParent(&app);
        app.installEventFilter(watcher);
    }
}

} // namespace Theme
