#include "dish_icons.h"

#include <QStringList>

namespace DishIcons {

namespace {
struct DishSprite {
    QStringList keywords;
    const char *path;
};

// 顺序敏感：先匹配具体的菜名，再匹配宽泛的关键词。
const DishSprite kSprites[] = {
    {{QStringLiteral("番茄鸡蛋面"), QStringLiteral("西红柿鸡蛋面"), QStringLiteral("番茄面")}, ":/images/sprites/dish_tomato_egg_noodles_v2.png"},
    {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("番茄炒蛋"), QStringLiteral("西红柿炒蛋"), QStringLiteral("番茄炒鸡蛋")}, ":/images/sprites/dish_tomato_egg_v3.png"},
    {{QStringLiteral("青椒肉丝"), QStringLiteral("尖椒肉丝"), QStringLiteral("辣椒炒肉")}, ":/images/sprites/dish_green_pepper_stir_v2.png"},
    {{QStringLiteral("鸡蛋羹"), QStringLiteral("蒸蛋"), QStringLiteral("水蒸蛋")}, ":/images/sprites/dish_egg_custard.png"},
    {{QStringLiteral("沙拉")}, ":/images/sprites/dish_veggie_salad_v2.png"},
    {{QStringLiteral("土豆牛肉"), QStringLiteral("红烧肉"), QStringLiteral("牛腩"), QStringLiteral("炖肉")}, ":/images/sprites/dish_braised_meat.png"},
    {{QStringLiteral("土豆丝")}, ":/images/sprites/dish_pepper_potato_shreds.png"},
    {{QStringLiteral("豆腐"), QStringLiteral("麻婆")}, ":/images/sprites/dish_tofu_soup.png"},
    {{QStringLiteral("香菇"), QStringLiteral("蘑菇"), QStringLiteral("菌菇")}, ":/images/sprites/dish_mushroom_egg.png"},
    {{QStringLiteral("土豆"), QStringLiteral("番茄炖"), QStringLiteral("西红柿炖")}, ":/images/sprites/dish_tomato_potato_stew.png"},
};
} // namespace

QString spritePathFor(const QString &dishName) {
    const QString name = dishName.trimmed();
    if (!name.isEmpty()) {
        for (const auto &entry : kSprites) {
            for (const auto &keyword : entry.keywords) {
                if (name.contains(keyword)) return QString::fromLatin1(entry.path);
            }
        }
    }
    return QStringLiteral(":/images/sprites/dish_empty_plate.png");
}

QPixmap pixmapFor(const QString &dishName, int size) {
    QPixmap source(spritePathFor(dishName));
    if (source.isNull()) source.load(QStringLiteral(":/images/sprites/dish_empty_plate.png"));
    return source.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QIcon iconFor(const QString &dishName, int size) {
    return QIcon(pixmapFor(dishName, size));
}

} // namespace DishIcons
