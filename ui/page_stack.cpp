#include "page_stack.h"

#include <QLayout>
#include <QPainter>
#include <QPaintEvent>

PageStack::PageStack(QWidget *parent) : QStackedWidget(parent) {
    // QStackedLayout 在部分 style（如 Windows 11）下带默认 contentsMargins，
    // 会让整页内容相对底图坐标系统一偏移（本机实测约 16px）。页面控件
    // 全部按底图坐标系定位，这里必须清零，否则木牌/表格整体偏右下。
    if (layout())
        layout()->setContentsMargins(0, 0, 0, 0);
}

void PageStack::paintEvent(QPaintEvent *event) {
    // 页面容器完全透明：华丽底图由底层 BackdropWidget 绘制。
    QStackedWidget::paintEvent(event);
}
