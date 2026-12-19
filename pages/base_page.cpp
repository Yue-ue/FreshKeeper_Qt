#include "base_page.h"

#include "../ui/backdrop.h"

#include <QFrame>
#include <QScrollArea>
#include <QVBoxLayout>

BasePage::BasePage(QWidget *parent)
    : QWidget(parent) {}

void BasePage::refreshData() {}

QVBoxLayout *BasePage::contentLayout(bool useScrollArea) {
    if (m_contentLayout) return m_contentLayout;

    auto *outer = new QVBoxLayout(this);
    const QRect inner = Backdrop::winRect(Backdrop::panelInner());
    outer->setContentsMargins(inner.left(), inner.top(),
                              Backdrop::WIN_W - inner.right(),
                              Backdrop::WIN_H - inner.bottom());
    outer->setSpacing(0);

    if (!useScrollArea) {
        m_contentLayout = outer;
        return m_contentLayout;
    }

    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("pageScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("pageContent"));
    m_contentLayout = new QVBoxLayout(content);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(0);

    scroll->setWidget(content);
    outer->addWidget(scroll);
    return m_contentLayout;
}
