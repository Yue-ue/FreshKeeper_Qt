#pragma once

#include <QColor>
#include <QString>

class QApplication;

// 全局主题：复古温馨风——深木桌面打底，奶油羊皮纸面板浮于其上，草绿 / 番茄红点缀。
// 所有界面只允许通过 Theme::Color 取色，或直接用 resources/styles/theme.qss 里的同名色值，
// 不要在页面里再写零散的十六进制颜色。
namespace Theme {

namespace Color {
inline constexpr const char *Paper = "#BC9166";        // 页面底：木桌渐变（浅端）
inline constexpr const char *PaperDeep = "#7A5335";    // 侧栏底：深木
inline constexpr const char *Card = "#FFFAEC";         // 卡片面：奶油
inline constexpr const char *CardHover = "#F8ECD1";    // 卡片 hover
inline constexpr const char *CardSunken = "#F3E6C9";   // 内嵌底（图标底、提示条）
inline constexpr const char *Border = "#C9A576";       // 常规描边
inline constexpr const char *BorderStrong = "#8A6240"; // 强调描边（羊皮纸面板）
inline constexpr const char *Ink = "#4B392C";          // 主文字
inline constexpr const char *InkSoft = "#8B7460";      // 次要文字
inline constexpr const char *Wood = "#8A5F42";         // 主按钮 / 木色
inline constexpr const char *WoodDeep = "#6D4A33";     // 木色深
inline constexpr const char *Green = "#6E9455";        // 正向（装盘、完成）
inline constexpr const char *GreenDeep = "#5A7C44";
inline constexpr const char *Tomato = "#C4553B";       // 负向（丢弃、过期）
inline constexpr const char *TomatoDeep = "#A8452F";
inline constexpr const char *Gold = "#D9A03C";         // 食光值高亮
} // namespace Color

// 便捷取色：Theme::c(Theme::Color::Wood)
inline QColor c(const char *hex) { return QColor(QString::fromLatin1(hex)); }

// 在 main() 里调用一次：装入全局样式表、统一调色板与 Fusion 风格。
void apply(QApplication *app);

} // namespace Theme
