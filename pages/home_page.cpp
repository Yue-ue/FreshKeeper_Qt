#include "home_page.h"

#include <algorithm>
#include <QAbstractItemView>
#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QSize>
#include <QVBoxLayout>
#include <functional>

#include "../database/database_manager.h"

namespace {
class ClickableStatCard : public QFrame {
public:
    explicit ClickableStatCard(QWidget *parent = nullptr) : QFrame(parent) {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
    }
    std::function<void()> clicked;
protected:
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && clicked) clicked();
        QFrame::mousePressEvent(event);
    }
};

struct QuickRecipe {
    QString name;
    QStringList ingredients;
};

QList<QuickRecipe> quickRecipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), {QStringLiteral("西红柿"), QStringLiteral("鸡蛋")} },
            {QStringLiteral("土豆牛肉"), {QStringLiteral("土豆"), QStringLiteral("牛肉")} },
            {QStringLiteral("蔬菜沙拉"), {QStringLiteral("生菜"), QStringLiteral("黄瓜"), QStringLiteral("番茄")} },
            {QStringLiteral("青椒肉丝"), {QStringLiteral("青椒"), QStringLiteral("猪肉")} },
            {QStringLiteral("番茄鸡蛋面"), {QStringLiteral("番茄"), QStringLiteral("鸡蛋"), QStringLiteral("面条")} },
            {QStringLiteral("鸡蛋羹"), {QStringLiteral("鸡蛋")} }};
}

bool ingredientMatches(const QString &stockName, const QString &needName) {
    if (stockName.contains(needName) || needName.contains(stockName)) return true;
    const bool tomato = (stockName.contains(QStringLiteral("西红柿")) || stockName.contains(QStringLiteral("番茄"))) && (needName.contains(QStringLiteral("西红柿")) || needName.contains(QStringLiteral("番茄")));
    return tomato;
}
}

HomePage::HomePage(QWidget *parent) : BasePage(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(34, 30, 34, 30);
    auto *title = new QLabel(QStringLiteral("食光里"), this);
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel(QStringLiteral("把家人的一日三餐，安安稳稳地放在心上。"), this);
    subtitle->setStyleSheet(QStringLiteral("color:#64746f;font-size:14px;"));
    layout->addWidget(title); layout->addWidget(subtitle); layout->addSpacing(24);

    auto *cards = new QGridLayout; cards->setSpacing(16);
    auto addCard = [this, cards](int column, const QString &caption, QLabel **value, const QString &color, int filterType) {
        auto *box = new ClickableStatCard(this); box->setStyleSheet(QStringLiteral("QFrame{background:%1;border-radius:14px;} QFrame:hover{background:%2;} QLabel{color:white;}").arg(color, QColor(color).lighter(112).name()));
        auto *boxLayout = new QVBoxLayout(box); boxLayout->setContentsMargins(20,16,20,16);
        auto *captionLabel = new QLabel(caption, box); captionLabel->setAttribute(Qt::WA_TransparentForMouseEvents); captionLabel->setStyleSheet(QStringLiteral("font-size:13px;"));
        *value = new QLabel(QStringLiteral("0"), box); (*value)->setAttribute(Qt::WA_TransparentForMouseEvents); (*value)->setStyleSheet(QStringLiteral("font-size:28px;font-weight:700;"));
        boxLayout->addWidget(captionLabel); boxLayout->addWidget(*value); cards->addWidget(box, 0, column);
        box->clicked = [this, filterType] { emit inventoryOverviewRequested(filterType); };
    };
    addCard(0, QStringLiteral("库存记录"), &m_totalLabel, QStringLiteral("#2f8069"), 0);
    addCard(1, QStringLiteral("临期食材"), &m_expiringLabel, QStringLiteral("#d9822b"), 1);
    addCard(2, QStringLiteral("已过期"), &m_expiredLabel, QStringLiteral("#b94a48"), 2);
    addCard(3, QStringLiteral("已用完"), &m_usedUpLabel, QStringLiteral("#7b8794"), 3);
    layout->addLayout(cards);
    layout->addSpacing(20);
    m_hintLabel = new QLabel(this); m_hintLabel->setWordWrap(true); m_hintLabel->setStyleSheet(QStringLiteral("background:#f0f6f3;color:#795848;padding:16px;border-radius:8px;")); layout->addWidget(m_hintLabel);
    auto *priorityTitle = new QLabel(QStringLiteral("优先处理"), this); priorityTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#795848;margin-top:8px;")); layout->addWidget(priorityTitle);
    m_priorityList = new QListWidget(this); m_priorityList->setObjectName("priorityList"); m_priorityList->setFocusPolicy(Qt::NoFocus); m_priorityList->setSelectionMode(QAbstractItemView::NoSelection); m_priorityList->setUniformItemSizes(true); m_priorityList->setStyleSheet(QStringLiteral("QListWidget#priorityList{border:1px solid #ead9cb;border-radius:10px;padding:4px;background:white;outline:0;} QListWidget#priorityList::item{padding:11px 12px;color:#30483f;border-bottom:1px solid #f1f3f2;} QListWidget#priorityList::item:hover{background:#f3f9f5;} QListWidget#priorityList::item:selected{background:#ffffff;color:#30483f;}")); m_priorityList->setMinimumHeight(120); layout->addWidget(m_priorityList);
    connect(m_priorityList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item && item->text().contains(QStringLiteral("暂无库存"))) emit navigateRequested(1);
    });
    auto *quickTitle = new QLabel(QStringLiteral("智能规划"), this); quickTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#795848;margin-top:8px;")); layout->addWidget(quickTitle);
    auto *quickLayout = new QHBoxLayout;
    auto *aiButton = new QPushButton(QStringLiteral("AI 制定计划"), this); aiButton->setStyleSheet(QStringLiteral("QPushButton{background:#704a3c;color:white;border:0;border-radius:8px;padding:10px 24px;font-weight:600;} QPushButton:hover{background:#28725f;}")); quickLayout->addWidget(aiButton); connect(aiButton, &QPushButton::clicked, this, &HomePage::aiAssistantRequested); auto *energyButton = new QPushButton(QStringLiteral("食光小屋"), this); energyButton->setStyleSheet(QStringLiteral("QPushButton{background:#e6f2ec;color:#28725f;border:0;border-radius:8px;padding:10px 24px;font-weight:600;} QPushButton:hover{background:#d4eadd;}")); quickLayout->addWidget(energyButton); connect(energyButton, &QPushButton::clicked, this, &HomePage::energyRequested); quickLayout->addStretch(); layout->addLayout(quickLayout);
    auto *dailyCard = new QFrame(this); dailyCard->setObjectName("dailyRecommendationCard"); dailyCard->setStyleSheet(QStringLiteral("QFrame#dailyRecommendationCard{background:#fffef9;border:1px solid #fffef9;border-radius:12px;} QLabel#dailyTitle{color:#9b641e;font-size:16px;font-weight:700;} QLabel#dailyRecommendation{color:#4d3923;font-size:20px;font-weight:700;} QLabel#dailyReason{color:#806d55;font-size:13px;} QPushButton#dailyRefreshButton{background:#fffef9;color:#9b641e;border:0;border-radius:7px;padding:6px 12px;} QPushButton#dailyRefreshButton:hover{background:#fffef9;}")); auto *dailyLayout = new QVBoxLayout(dailyCard); dailyLayout->setContentsMargins(18,14,18,14); dailyLayout->setSpacing(5); auto *dailyHeader = new QHBoxLayout; auto *dailyTitle = new QLabel(QStringLiteral("每日推荐"), dailyCard); dailyTitle->setObjectName("dailyTitle"); dailyHeader->addWidget(dailyTitle); dailyHeader->addStretch(); auto *refreshButton = new QPushButton(QStringLiteral("刷新推荐"), dailyCard); refreshButton->setObjectName("dailyRefreshButton"); dailyHeader->addWidget(refreshButton); dailyLayout->addLayout(dailyHeader); m_dailyRecommendation = new QLabel(QStringLiteral("正在读取库存…"), dailyCard); m_dailyRecommendation->setObjectName("dailyRecommendation"); dailyLayout->addWidget(m_dailyRecommendation); m_dailyReason = new QLabel(dailyCard); m_dailyReason->setObjectName("dailyReason"); m_dailyReason->setWordWrap(true); m_dailyReason->hide(); dailyLayout->addWidget(m_dailyReason); layout->addWidget(dailyCard);
    connect(refreshButton, &QPushButton::clicked, this, [this] { m_recommendationDate = QDate(); updateDailyRecommendation(DatabaseManager::listIngredients()); });
    layout->addStretch();
}

void HomePage::refreshData() {
    if (!m_totalLabel) return;
    DatabaseManager::settleDailyBonus();
    const auto items = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate();
    int expiring = 0; int expired = 0; int usedUp = 0;
    for (const Ingredient &item : items) { if (item.quantity <= 0) { ++usedUp; continue; } const int days = today.daysTo(item.expiryDate); if (days < 0) ++expired; else if (days <= 3) ++expiring; }
    m_totalLabel->setText(QString::number(items.size())); m_expiringLabel->setText(QString::number(expiring)); m_expiredLabel->setText(QString::number(expired)); if (m_usedUpLabel) m_usedUpLabel->setText(QString::number(usedUp));
    const int healthScore = qMax(0, 100 - expired * 35 - expiring * 10);
    if (items.isEmpty()) m_hintLabel->setText(QStringLiteral("库存健康度：等待建档 · 先添加几种常用食材，系统就能开始提醒和推荐。"));
    else if (expired > 0) m_hintLabel->setText(QStringLiteral("库存健康度：%1 分 · 有 %2 种食材已过期，另有 %3 种食材将在 3 天内到期，建议优先处理。").arg(healthScore).arg(expired).arg(expiring));
    else if (expiring > 0) m_hintLabel->setText(QStringLiteral("库存健康度：%1 分 · 有 %2 种食材将在 3 天内到期，建议优先使用。").arg(healthScore).arg(expiring));
    else m_hintLabel->setText(QStringLiteral("库存健康度：%1 分 · 目前没有临期食材，库存状态良好。").arg(healthScore));
    updateDailyRecommendation(items);
    if (m_priorityList) { m_priorityList->clear(); QList<Ingredient> priority; for (const auto &item : items) if (item.quantity > 0) priority.append(item); std::sort(priority.begin(), priority.end(), [today](const Ingredient &a, const Ingredient &b) { return today.daysTo(a.expiryDate) < today.daysTo(b.expiryDate); }); const int limit = qMin(5, priority.size()); for (int i=0; i<limit; ++i) { const auto &item = priority.at(i); const int days=today.daysTo(item.expiryDate); const QString state=days<0?QStringLiteral("已过期"):days<=3?QStringLiteral("临期 · 还剩 %1 天").arg(days):QStringLiteral("还剩 %1 天").arg(days); auto *row = new QListWidgetItem(QStringLiteral("%1    %2 %3    ·    %4").arg(item.name).arg(item.quantity).arg(item.unit).arg(state), m_priorityList); row->setSizeHint(QSize(0, 42)); if(days<0)row->setForeground(QColor("#b94a48"));else if(days<=3)row->setForeground(QColor("#d9822b")); } if (limit==0) { const bool emptyInventory = items.isEmpty(); auto *empty = new QListWidgetItem(emptyInventory?QStringLiteral("暂无库存，请先到“食材管理”添加食材。"):QStringLiteral("当前没有需要优先处理的库存。"), m_priorityList); empty->setSizeHint(QSize(0, 52)); empty->setForeground(QColor("#8b7467")); m_priorityList->setCursor(emptyInventory ? Qt::PointingHandCursor : Qt::ArrowCursor); } else { m_priorityList->setCursor(Qt::ArrowCursor); } }
}

void HomePage::updateDailyRecommendation(const QList<Ingredient> &items) {
    if (!m_dailyRecommendation || !m_dailyReason) return;
    const QDate today = QDate::currentDate();
    QStringList avoidTerms;
    for (const auto &member : DatabaseManager::listFamilyPreferences()) {
        avoidTerms.append(member.dislikes.split(QRegularExpression(QStringLiteral("[,，、;；\\s]+")), Qt::SkipEmptyParts));
        avoidTerms.append(member.allergies.split(QRegularExpression(QStringLiteral("[,，、;；\\s]+")), Qt::SkipEmptyParts));
    }
    if (items.isEmpty()) { m_dailyRecommendation->setText(QStringLiteral("没有库存")); m_dailyReason->clear(); return; }
    const auto isAvoided = [&avoidTerms](const QString &ingredient) { for (const QString &term : avoidTerms) if (!term.trimmed().isEmpty() && (ingredient.contains(term.trimmed()) || term.trimmed().contains(ingredient))) return true; return false; };
    struct Candidate { QString name; int score = 0; };
    QList<Candidate> candidates;
    for (const auto &recipe : quickRecipes()) {
        int score = 0;
        for (const auto &need : recipe.ingredients) {
            if (isAvoided(need)) { score -= 1000; continue; }
            for (const auto &item : items) {
                if (item.quantity > 0 && item.expiryDate >= today && ingredientMatches(item.name, need)) { score += 100; if (today.daysTo(item.expiryDate) <= 3) score += 25; break; }
            }
        }
        candidates.append({recipe.name, score});
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) { if (a.score != b.score) return a.score > b.score; return a.name < b.name; });
    QStringList names;
    for (const auto &candidate : candidates) if (candidate.score > -1000 && !names.contains(candidate.name)) { names.append(candidate.name); if (names.size() == 2) break; }
    while (names.size() < 2) names.append(candidates.at(names.size()).name);
    m_dailyRecommendation->setText(names.join(QStringLiteral("  ·  "))); m_dailyReason->clear();
}

