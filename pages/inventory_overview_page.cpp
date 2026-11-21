#include "inventory_overview_page.h"

#include <QAbstractItemView>
#include <QDate>
#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/ornament.h"

InventoryOverviewPage::InventoryOverviewPage(QWidget *parent) : BasePage(parent) {
    auto *layout = contentLayout(); layout->setContentsMargins(0,0,0,0); layout->setSpacing(8);
    auto *titleRow = new QHBoxLayout; auto *titleBox = new QVBoxLayout; m_title = new QLabel(this); m_title->setObjectName("overviewPageTitle"); auto *subtitle = new ChipLabel(QStringLiteral("点击首页数据卡片进入对应查看页面，库存信息在这里集中呈现"), this); subtitle->setObjectName("noteChip"); titleBox->addWidget(m_title); titleBox->addWidget(subtitle); titleRow->addLayout(titleBox); titleRow->addStretch(); auto *backButton = new QPushButton(QStringLiteral("返回上一页"), this); backButton->setObjectName("backButton"); backButton->setProperty("role","soft"); backButton->setCursor(Qt::PointingHandCursor); backButton->setMinimumHeight(38); titleRow->addWidget(backButton, 0, Qt::AlignTop); layout->addLayout(titleRow);
    
    auto *toolbar = new QFrame(this); toolbar->setObjectName("overviewToolbar"); auto *toolbarLayout = new QHBoxLayout(toolbar); toolbarLayout->setContentsMargins(14,10,14,10); m_summary = new QLabel(toolbar); m_summary->setObjectName("overviewPageSubtitle"); toolbarLayout->addWidget(m_summary); toolbarLayout->addStretch(); m_restoreButton = new QPushButton(QStringLiteral("恢复选中食材"), toolbar); m_restoreButton->setProperty("role", "primary"); m_restoreButton->setVisible(false); toolbarLayout->addWidget(m_restoreButton); auto *dateHint = new QLabel(QStringLiteral("过期范围"), toolbar); dateHint->setObjectName("dateFilterHint"); toolbarLayout->addWidget(dateHint); m_startDate = new QDateEdit(toolbar); m_startDate->setCalendarPopup(true); m_startDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd")); toolbarLayout->addWidget(m_startDate); m_dateSeparator = new QLabel(QStringLiteral("至"), toolbar); toolbarLayout->addWidget(m_dateSeparator); m_endDate = new QDateEdit(toolbar); m_endDate->setCalendarPopup(true); m_endDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd")); toolbarLayout->addWidget(m_endDate); m_applyDateButton = new QPushButton(QStringLiteral("应用"), toolbar); m_applyDateButton->setObjectName("applyDateButton"); m_applyDateButton->setProperty("role","primary"); toolbarLayout->addWidget(m_applyDateButton); layout->addWidget(toolbar);
    m_table = new QTableWidget(this); m_table->setColumnCount(7); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"),QStringLiteral("分类"),QStringLiteral("数量"),QStringLiteral("单位"),QStringLiteral("保质期"),QStringLiteral("状态"),QStringLiteral("编号")}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->setAlternatingRowColors(true); m_table->setShowGrid(false); m_table->setFocusPolicy(Qt::NoFocus); m_table->verticalHeader()->setVisible(false); m_table->verticalHeader()->setDefaultSectionSize(30); m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); m_table->setColumnHidden(6, true); layout->addWidget(m_table,1);
    // 空状态：没有数据时用插画卡替代表格，避免整页留白
    m_emptyState = new QFrame(this);
    m_emptyState->setObjectName(QStringLiteral("emptyState"));
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(30, 28, 30, 28);
    emptyLayout->setSpacing(10);
    emptyLayout->setAlignment(Qt::AlignCenter);
    auto *emptyIcon = new QLabel(m_emptyState);
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyIcon->setPixmap(QPixmap(QStringLiteral(":/images/sprites/dish_empty_plate.png")).scaled(104, 104, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_emptyTitle = new QLabel(m_emptyState);
    m_emptyTitle->setObjectName(QStringLiteral("emptyStateTitle"));
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    m_emptyHint = new QLabel(m_emptyState);
    m_emptyHint->setObjectName(QStringLiteral("emptyStateHint"));
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setWordWrap(true);
    auto *emptyBack = new QPushButton(QStringLiteral("返回首页"), m_emptyState);
    emptyBack->setProperty("role", "soft");
    emptyBack->setCursor(Qt::PointingHandCursor);
    emptyBack->setMinimumHeight(36);
    emptyLayout->addWidget(emptyIcon, 0, Qt::AlignCenter);
    emptyLayout->addWidget(m_emptyTitle);
    emptyLayout->addWidget(m_emptyHint);
    emptyLayout->addSpacing(6);
    emptyLayout->addWidget(emptyBack, 0, Qt::AlignHCenter);
    layout->addWidget(m_emptyState, 1);
    m_emptyState->hide();
    connect(emptyBack, &QPushButton::clicked, this, &InventoryOverviewPage::backRequested);
    connect(m_restoreButton, &QPushButton::clicked, this, [this] { const int row = m_table->currentRow(); if (row < 0 || !m_table->item(row, 6)) return; QString error; if (!DatabaseManager::restoreIngredient(m_table->item(row, 6)->text().toInt(), &error)) { m_summary->setText(error); return; } refreshData(); });
    connect(m_applyDateButton, &QPushButton::clicked, this, [this] { if (m_startDate->date() > m_endDate->date()) { const QDate end = m_endDate->date(); m_endDate->setDate(m_startDate->date()); m_startDate->setDate(end); } refreshData(); });    connect(backButton, &QPushButton::clicked, this, &InventoryOverviewPage::backRequested);
    setFilterType(0);
}

void InventoryOverviewPage::setFilterType(int filterType) {
    m_filterType = filterType;
    const bool expiredView = filterType == 2;
    if (m_restoreButton) m_restoreButton->setVisible(filterType == 4);
    const QDate today = QDate::currentDate();
    if (m_startDate) m_startDate->setDate(today.addDays(-6));
    if (m_endDate) m_endDate->setDate(today);
    if (m_startDate) m_startDate->setVisible(expiredView);
    if (m_dateSeparator) m_dateSeparator->setVisible(expiredView);
    if (m_endDate) m_endDate->setVisible(expiredView);
    if (m_applyDateButton) m_applyDateButton->setVisible(expiredView);
    if (auto *hint = findChild<QLabel *>(QStringLiteral("dateFilterHint"))) hint->setVisible(expiredView);
    refreshData();
}

void InventoryOverviewPage::refreshData() {
    const QStringList titles = {QStringLiteral("全部库存"),QStringLiteral("临期食材"),QStringLiteral("已过期食材"),QStringLiteral("已用完食材"),QStringLiteral("食材回收站")}; m_title->setText(titles.value(m_filterType, QStringLiteral("库存查看")));
    const auto items = DatabaseManager::listIngredients({}, m_filterType == 4); const QDate today = QDate::currentDate(); m_table->setRowCount(0); int count=0;
    const QDate rangeStart = m_startDate ? m_startDate->date() : today.addDays(-6); const QDate rangeEnd = m_endDate ? m_endDate->date() : today;
    for(const auto &item:items){const int days=today.daysTo(item.expiryDate);const bool expired=item.quantity>0&&days<0;const bool expiring=item.quantity>0&&days>=0&&days<=3;const bool usedUp=item.quantity<=0;const bool expiredInRange=expired&&item.expiryDate>=rangeStart&&item.expiryDate<=rangeEnd;const bool show=m_filterType==4?item.archived:(m_filterType==0||(m_filterType==1&&expiring)||(m_filterType==2&&expiredInRange)||(m_filterType==3&&usedUp));if(!show)continue;const QString status=item.archived?QStringLiteral("已归档"):(usedUp?QStringLiteral("已用完"):(expired?QStringLiteral("已过期"):(expiring?QStringLiteral("临期"):QStringLiteral("正常"))));const int row=m_table->rowCount();m_table->insertRow(row);const QList<QString> values={item.name,item.category,QString::number(item.quantity,'f',3),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status,QString::number(item.id)};for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col)));if(status==QStringLiteral("临期"))m_table->item(row,5)->setForeground(QColor("#C9822B"));else if(status==QStringLiteral("已过期"))m_table->item(row,5)->setForeground(QColor("#C4553B"));else if(status==QStringLiteral("已用完"))m_table->item(row,5)->setForeground(QColor("#A08C74"));++count;}
    m_summary->setText(count==0?QStringLiteral("当前分类暂无食材"):QStringLiteral("共 %1 条记录 · 数据会随库存变化自动更新").arg(count));
    const QStringList emptyTitles = {QStringLiteral("还没有任何食材"), QStringLiteral("眼下没有临期食材"), QStringLiteral("所选范围内没有过期食材"), QStringLiteral("没有已用完的食材"), QStringLiteral("回收站是空的")};
    const QStringList emptyHints = {QStringLiteral("去左侧「食材管理」记下第一份库存，保质期会自动帮你算好"), QStringLiteral("三天内没有食材要过期，冰箱状态不错"), QStringLiteral("可以调整上方日期范围后再查看"), QStringLiteral("食材用完后会归档到这里，方便复盘采购"), QStringLiteral("移入回收站的食材会保留历史记录，可在这里恢复")};
    if (m_restoreButton) m_restoreButton->setEnabled(m_filterType == 4 && count > 0);
    const bool empty = count == 0;
    if (m_emptyState) {
        if (m_emptyTitle) m_emptyTitle->setText(emptyTitles.value(m_filterType, emptyTitles.first()));
        if (m_emptyHint) m_emptyHint->setText(emptyHints.value(m_filterType, emptyHints.first()));
        m_emptyState->setVisible(empty);
        m_table->setVisible(!empty);
    }
}

