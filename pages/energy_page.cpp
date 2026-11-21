#include "energy_page.h"

#include <QAbstractItemView>
#include <QColor>
#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/ornament.h"
#include "../ui/feedback.h"

EnergyPage::EnergyPage(QWidget *parent) : BasePage(parent) {
    auto *layout = contentLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("食光小屋"), this); title->setObjectName("pageTitle"); title->hide();
    auto *subtitle = new ChipLabel(QStringLiteral("每一次合理消耗，都会让家的小厨房更有活力。"), this); subtitle->setObjectName("noteChip");
    titleBox->addWidget(title); titleBox->addWidget(subtitle); header->addLayout(titleBox); header->addStretch();
    auto *refresh = new QPushButton(QStringLiteral("刷新能量"), this); refresh->setObjectName("energySoftButton"); refresh->setProperty("role", "soft"); header->addWidget(refresh); layout->addLayout(header);
    

    auto *energyCard = new QFrame(this); energyCard->setObjectName("energyCard");
    auto *energyLayout = new QVBoxLayout(energyCard); energyLayout->setContentsMargins(22, 18, 22, 18); energyLayout->setSpacing(10);
    auto *energyRow = new QHBoxLayout; energyRow->setSpacing(14);
    auto *pointsBox = new QVBoxLayout; auto *pointsCaption = new QLabel(QStringLiteral("当前食光值"), energyCard); pointsCaption->setObjectName("energyCaption"); m_pointsLabel = new QLabel(QStringLiteral("0"), energyCard); m_pointsLabel->setObjectName("energyPoints"); auto *pointsRow = new QHBoxLayout; pointsRow->setSpacing(8); pointsRow->addWidget(Decor::spriteLabel(QStringLiteral(":/images/deco/deco_citrus.png"), 24, energyCard), 0, Qt::AlignVCenter); pointsRow->addWidget(pointsCaption); pointsRow->addStretch(); pointsBox->addLayout(pointsRow); pointsBox->addWidget(m_pointsLabel); energyRow->addLayout(pointsBox);
    auto *levelBox = new QVBoxLayout; m_levelLabel = new QLabel(QStringLiteral("Lv.1"), energyCard); m_levelLabel->setObjectName("energyLevel"); m_progressLabel = new QLabel(QStringLiteral("距离下一等级还需 100 分"), energyCard); m_progressLabel->setObjectName("energyProgressText"); auto *levelRow = new QHBoxLayout; levelRow->setSpacing(8); levelRow->addWidget(Decor::spriteLabel(QStringLiteral(":/images/deco/deco_seal.png"), 30, energyCard), 0, Qt::AlignBottom); levelRow->addWidget(m_levelLabel); levelRow->addStretch(); levelBox->addLayout(levelRow); levelBox->addWidget(m_progressLabel); energyRow->addLayout(levelBox, 1);
    m_progressBar = new QProgressBar(energyCard); m_progressBar->setRange(0, 100); m_progressBar->setValue(0); m_progressBar->setTextVisible(false); m_progressBar->setMinimumWidth(120); m_progressBar->setObjectName("energyProgressBar"); energyRow->addWidget(m_progressBar); energyLayout->addLayout(energyRow);
    m_gameButton = new QPushButton(QStringLiteral("开始今日小厨师"), energyCard); m_gameButton->setObjectName("energyGameButton"); m_gameButton->setProperty("role", "primary"); m_gameButton->setCursor(Qt::PointingHandCursor); energyLayout->addWidget(m_gameButton, 0, Qt::AlignRight); layout->addWidget(energyCard);

    auto *stats = new QGridLayout; stats->setSpacing(12);
    m_rescueLabel = new QLabel(this); m_cookLabel = new QLabel(this); m_wasteLabel = new QLabel(this);
    const QList<QPair<QLabel *, QString>> statItems = {{m_rescueLabel, QStringLiteral("临期救援")}, {m_cookLabel, QStringLiteral("完成烹饪")}, {m_wasteLabel, QStringLiteral("食材浪费")}};
    for (int i = 0; i < statItems.size(); ++i) { auto *card = new QFrame(this); card->setObjectName("miniStat"); auto *box = new QVBoxLayout(card); box->setContentsMargins(16, 11, 16, 11); auto *caption = new QLabel(statItems.at(i).second, card); caption->setObjectName("miniStatCaption"); statItems.at(i).first->setObjectName("miniStatValue"); box->addWidget(caption); box->addWidget(statItems.at(i).first); stats->addWidget(card, 0, i); }
    layout->addLayout(stats);

    auto *historyTitle = new QLabel(QStringLiteral("积分明细"), this); historyTitle->setObjectName("energySectionTitle"); layout->addWidget(historyTitle);
    m_eventsTable = new QTableWidget(this); m_eventsTable->setObjectName("energyEvents"); m_eventsTable->setColumnCount(4); m_eventsTable->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("行为"), QStringLiteral("说明"), QStringLiteral("积分")}); m_eventsTable->setEditTriggers(QAbstractItemView::NoEditTriggers); m_eventsTable->setSelectionMode(QAbstractItemView::NoSelection); m_eventsTable->setShowGrid(false); m_eventsTable->verticalHeader()->setVisible(false); m_eventsTable->verticalHeader()->setDefaultSectionSize(28); m_eventsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents); m_eventsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents); m_eventsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch); m_eventsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents); m_eventsTable->setMinimumHeight(110); layout->addWidget(m_eventsTable, 1);

    connect(refresh, &QPushButton::clicked, this, &EnergyPage::refreshData);
    connect(m_gameButton, &QPushButton::clicked, this, &EnergyPage::startCookingGame);
    refreshData();
}

void EnergyPage::refreshData() {
    if (!m_eventsTable) return;
    DatabaseManager::settleDailyBonus();
    const int points = DatabaseManager::totalPoints();
    const int level = DatabaseManager::currentLevel();
    const int progress = points % 100;
    const auto events = DatabaseManager::listPointEvents(100);
    m_pointsLabel->setText(QString::number(points));
    m_levelLabel->setText(QStringLiteral("Lv.%1").arg(level));
    m_progressLabel->setText(progress == 0 ? QStringLiteral("距离下一等级还需 100 分") : QStringLiteral("距离下一等级还需 %1 分").arg(100 - progress));
    m_progressBar->setValue(progress);
    int rescue = 0, cooked = 0, wasted = 0;
    for (const auto &event : events) { if (event.eventType == QStringLiteral("临期救援")) ++rescue; if (event.eventType == QStringLiteral("完成烹饪")) ++cooked; if (event.eventType == QStringLiteral("食材丢弃")) ++wasted; }
    m_rescueLabel->setText(QString::number(rescue)); m_cookLabel->setText(QString::number(cooked)); m_wasteLabel->setText(QString::number(wasted));
    m_eventsTable->setRowCount(0);
    for (const auto &event : events) { const int row = m_eventsTable->rowCount(); m_eventsTable->insertRow(row); const QString score = event.points > 0 ? QStringLiteral("+%1").arg(event.points) : QString::number(event.points); const QList<QString> values = {event.createdAt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm")), event.eventType, event.description, score}; for (int col = 0; col < values.size(); ++col) m_eventsTable->setItem(row, col, new QTableWidgetItem(values.at(col))); m_eventsTable->item(row, 3)->setForeground(event.points >= 0 ? QColor("#6E9455") : QColor("#C4553B")); }
    if (m_eventsTable->rowCount() == 0) { m_eventsTable->setRowCount(1); auto *empty = new QTableWidgetItem(QStringLiteral("还没有积分记录，完成一次食材消耗就能获得食光值。")); empty->setTextAlignment(Qt::AlignCenter); empty->setForeground(QColor("#8B7460")); m_eventsTable->setItem(0, 0, empty); m_eventsTable->setSpan(0, 0, 1, 4); }
}

void EnergyPage::startCookingGame() {
    const int points = DatabaseManager::totalPoints();
    bool firstPlay = true;
    for (const auto &event : DatabaseManager::listPointEvents(1000)) if (event.eventType == QStringLiteral("小游戏体验")) { firstPlay = false; break; }
    if (!firstPlay && points < 5) { Feedback::show(this, QStringLiteral("还差一点能量"), QStringLiteral("开始小游戏需要 5 食光值。先完成一次正常消耗或临期救援，就可以来厨房玩啦。"), Feedback::Kind::Information); return; }
    QString error;
    const QString key = QStringLiteral("game:%1").arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddhhmmsszzz")));
    const int cost = firstPlay ? 0 : -5;
    const QString description = firstPlay ? QStringLiteral("首次体验今日小厨师（免费）") : QStringLiteral("进入今日小厨师");
    if (!DatabaseManager::addPointEvent(key, QStringLiteral("小游戏体验"), cost, description, &error)) { Feedback::show(this, QStringLiteral("无法开始"), error, Feedback::Kind::Warning); return; }
    emit cookingGameRequested();
}
