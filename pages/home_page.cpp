#include "home_page.h"

#include <algorithm>
#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "../database/database_manager.h"

HomePage::HomePage(QWidget *parent) : BasePage(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(34, 30, 34, 30);
    auto *title = new QLabel(QStringLiteral("鲜存管家"), this);
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel(QStringLiteral("记录库存，减少浪费，让每一份食材都被好好利用。"), this);
    subtitle->setStyleSheet(QStringLiteral("color:#64746f;font-size:14px;"));
    layout->addWidget(title); layout->addWidget(subtitle); layout->addSpacing(24);

    auto *cards = new QGridLayout; cards->setSpacing(16);
    auto addCard = [this, cards](int column, const QString &caption, QLabel **value, const QString &color) {
        auto *box = new QFrame(this); box->setStyleSheet(QStringLiteral("QFrame{background:%1;border-radius:12px;} QLabel{color:white;} ").arg(color));
        auto *boxLayout = new QVBoxLayout(box); boxLayout->setContentsMargins(20,16,20,16);
        auto *captionLabel = new QLabel(caption, box); captionLabel->setStyleSheet(QStringLiteral("font-size:13px;"));
        *value = new QLabel(QStringLiteral("0"), box); (*value)->setStyleSheet(QStringLiteral("font-size:28px;font-weight:700;"));
        boxLayout->addWidget(captionLabel); boxLayout->addWidget(*value); cards->addWidget(box, 0, column);
    };
    addCard(0, QStringLiteral("库存记录"), &m_totalLabel, QStringLiteral("#2f8069"));
    addCard(1, QStringLiteral("临期食材"), &m_expiringLabel, QStringLiteral("#d9822b"));
    addCard(2, QStringLiteral("已过期"), &m_expiredLabel, QStringLiteral("#b94a48"));
    addCard(3, QStringLiteral("已用完"), &m_usedUpLabel, QStringLiteral("#7b8794"));
    layout->addLayout(cards);
    layout->addSpacing(20);
    m_hintLabel = new QLabel(this); m_hintLabel->setWordWrap(true); m_hintLabel->setStyleSheet(QStringLiteral("background:#f0f6f3;color:#315b4d;padding:16px;border-radius:8px;")); layout->addWidget(m_hintLabel);
    auto *priorityTitle = new QLabel(QStringLiteral("优先处理"), this); priorityTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#315b4d;margin-top:8px;")); layout->addWidget(priorityTitle);
    m_priorityList = new QListWidget(this); m_priorityList->setStyleSheet(QStringLiteral("QListWidget{border:1px solid #edf0ee;border-radius:8px;padding:4px;background:white;} QListWidget::item{padding:10px;border-bottom:1px solid #f1f3f2;}")); m_priorityList->setMinimumHeight(120); layout->addWidget(m_priorityList);
    auto *quickTitle = new QLabel(QStringLiteral("快捷操作"), this); quickTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#315b4d;margin-top:8px;")); layout->addWidget(quickTitle);
    auto *quickLayout = new QHBoxLayout; const QList<QPair<QString, int>> actions = {{QStringLiteral("添加食材"),1},{QStringLiteral("查看菜谱"),2},{QStringLiteral("查看记录"),3}}; for (const auto &action : actions) { auto *button = new QPushButton(action.first, this); button->setStyleSheet(QStringLiteral("QPushButton{background:#eaf4ef;color:#286650;border:0;border-radius:8px;padding:9px 18px;} QPushButton:hover{background:#d5eadf;}")); quickLayout->addWidget(button); connect(button,&QPushButton::clicked,this,[this,action]{emit navigateRequested(action.second);}); } quickLayout->addStretch(); layout->addLayout(quickLayout);
    layout->addStretch();
}

void HomePage::refreshData() {
    if (!m_totalLabel) return;
    const auto items = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate();
    int expiring = 0; int expired = 0; int usedUp = 0;
    for (const Ingredient &item : items) { if (item.quantity <= 0) { ++usedUp; continue; } const int days = today.daysTo(item.expiryDate); if (days < 0) ++expired; else if (days <= 3) ++expiring; }
    m_totalLabel->setText(QString::number(items.size())); m_expiringLabel->setText(QString::number(expiring)); m_expiredLabel->setText(QString::number(expired)); if (m_usedUpLabel) m_usedUpLabel->setText(QString::number(usedUp));
    m_hintLabel->setText(expiring > 0 ? QStringLiteral("提醒：有 %1 种食材将在 3 天内到期，建议优先使用。").arg(expiring) : QStringLiteral("目前没有临期食材，库存状态良好。"));
    if (m_priorityList) { m_priorityList->clear(); QList<Ingredient> priority; for (const auto &item : items) if (item.quantity > 0) priority.append(item); std::sort(priority.begin(), priority.end(), [today](const Ingredient &a, const Ingredient &b) { return today.daysTo(a.expiryDate) < today.daysTo(b.expiryDate); }); const int limit = qMin(5, priority.size()); for (int i=0; i<limit; ++i) { const auto &item = priority.at(i); const int days=today.daysTo(item.expiryDate); const QString state=days<0?QStringLiteral("已过期"):QStringLiteral("还剩 %1 天").arg(days); m_priorityList->addItem(QStringLiteral("%1    %2 %3    ·    %4").arg(item.name).arg(item.quantity).arg(item.unit).arg(state)); } if (limit==0) m_priorityList->addItem(items.isEmpty()?QStringLiteral("暂无库存，请先到“食材管理”添加食材。"):QStringLiteral("当前没有需要优先处理的库存。")); }
}
