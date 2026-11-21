#pragma once

#include <QStackedWidget>

// 主页面容器：羊皮纸面板 + 四角木钉装饰，呼应复古木板钉装的观感。
class PageStack : public QStackedWidget {
    Q_OBJECT

public:
    explicit PageStack(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
