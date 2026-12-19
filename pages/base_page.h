#pragma once

#include <QWidget>

class QVBoxLayout;

class BasePage : public QWidget {
    Q_OBJECT

public:
    explicit BasePage(QWidget *parent = nullptr);
    virtual void refreshData();

protected:
    // 页面可按需使用滚动容器；高频操作页可关闭页面滚动，避免整页上下滑动。
    // 约定：页面构造函数第一行用 contentLayout() 取代 new QVBoxLayout(this)。
    QVBoxLayout *contentLayout(bool useScrollArea = true);

private:
    QVBoxLayout *m_contentLayout = nullptr;
};
