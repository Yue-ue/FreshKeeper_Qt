#pragma once

#include <QWidget>

class QVBoxLayout;

class BasePage : public QWidget {
    Q_OBJECT

public:
    explicit BasePage(QWidget *parent = nullptr);
    virtual void refreshData();

protected:
    // 页面内容布局：自动套一层 QScrollArea，窗口缩到 900x560 时也不会裁掉内容。
    // 约定：页面构造函数第一行用 contentLayout() 取代 new QVBoxLayout(this)。
    QVBoxLayout *contentLayout();

private:
    QVBoxLayout *m_contentLayout = nullptr;
};
