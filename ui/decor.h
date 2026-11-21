#pragma once

#include <QString>

class QFrame;
class QLabel;
class QWidget;

// 复古风装饰元素的小工厂：页面统一从这里取装饰件，避免各处重复绘制代码。
namespace Decor {

// 缝合虚线分隔条（羊皮纸缝线风格），放在页头下方。
QFrame *stitchedRule(QWidget *parent);

// 从 qrc 精灵图取一张等比缩放的小图（蔬菜、厨具、图标等）。
QLabel *spriteLabel(const QString &spritePath, int size, QWidget *parent);

} // namespace Decor
