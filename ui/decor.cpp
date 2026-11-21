#include "decor.h"

#include <QFrame>
#include <QLabel>
#include <QPixmap>
#include <QWidget>

namespace Decor {

QFrame *stitchedRule(QWidget *parent) {
    auto *rule = new QFrame(parent);
    rule->setObjectName(QStringLiteral("pageStitch"));
    rule->setFixedHeight(2);
    return rule;
}

QLabel *spriteLabel(const QString &spritePath, int size, QWidget *parent) {
    auto *label = new QLabel(parent);
    QPixmap pm(spritePath);
    if (!pm.isNull()) {
        label->setPixmap(pm.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    label->setFixedSize(size, size);
    return label;
}

} // namespace Decor
