#pragma once

#include <QIcon>
#include <QPixmap>
#include <QString>

// 菜品配图统一入口：按菜名关键词匹配 resources 里的成品菜 sprite。
// 点菜台、订单看板等需要「菜名 + 小图」的地方都从这里取，避免各处硬编码 qrc 路径。
namespace DishIcons {

QString spritePathFor(const QString &dishName);
QPixmap pixmapFor(const QString &dishName, int size = 44);
QIcon iconFor(const QString &dishName, int size = 44);

} // namespace DishIcons
