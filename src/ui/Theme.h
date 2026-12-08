#pragma once

#include <QColor>

class QApplication;

// 界面配色与全局样式。颜色按系统调色板的明暗自动切换，供 QSS 与自绘委托共用。
namespace Theme {

struct Colors
{
    QColor window;        // 对话框、设置页背景
    QColor panel;         // 历史面板背景
    QColor card;          // 列表卡片背景
    QColor cardHover;     // 卡片悬停
    QColor cardSelected;  // 卡片选中
    QColor segmentActive; // 分段控件选中项背景
    QColor text;
    QColor textMuted;
    QColor border;
    QColor accent;
    QColor accentText;
    QColor searchBg;
    QColor tagBg;
    QColor favorite; // 收藏星标
    QColor shadow;
};

bool isDark();
const Colors &colors();

// 读取当前调色板并应用全局样式；系统主题变化时会自动重新应用。
void install(QApplication &app);

} // namespace Theme
