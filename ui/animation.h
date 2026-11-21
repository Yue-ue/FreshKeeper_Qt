#pragma once

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPointer>
#include <QPropertyAnimation>
#include <QWidget>

// 轻量动效工具：统一全局淡入效果（页面切换 / 弹窗弹出）。
// 用完即拆 QGraphicsOpacityEffect，避免常驻特效拖慢渲染。
namespace Anim {

inline void fadeIn(QWidget *widget, int duration = 200, qreal from = 0.0) {
    if (!widget) return;
    auto *effect = new QGraphicsOpacityEffect(widget);
    effect->setOpacity(from);
    widget->setGraphicsEffect(effect);
    auto *animation = new QPropertyAnimation(effect, "opacity", widget);
    animation->setDuration(duration);
    animation->setStartValue(from);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<QWidget> guard(widget);
    QObject::connect(animation, &QPropertyAnimation::finished, widget, [guard]() {
        if (guard) guard->setGraphicsEffect(nullptr);  // 特效用完即卸，恢复原生绘制
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace Anim
