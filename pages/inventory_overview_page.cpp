#include "inventory_overview_page.h"

#include <QAbstractItemView>
#include <QDate>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/feedback.h"

InventoryOverviewPage::InventoryOverviewPage(QWidget *parent) : BasePage(parent) {
    setStyleSheet(QStringLiteral(
        "QLabel#overviewPageTitle{color:#704a3c;font-size:26px;font-weight:700;} QLabel#overviewPageSubtitle{color:#8b7467;font-size:13px;} "
        "QFrame#overviewToolbar{background:#fffef9;border:1px solid #ead9cb;border-radius:10px;} QLabel#dateFilterHint{color:#527067;font-weight:600;} QPushButton#backButton,QPushButton#applyDateButton{background:#fffef9;color:#8a5a44;border:0;border-radius:8px;padding:8px 18px;} QPushButton#backButton:hover,QPushButton#applyDateButton:hover{background:#d5e9df;} QDateEdit{background:#ffffff;border:1px solid #d7e2dd;border-radius:7px;padding:6px 8px;color:#253b34;} QDateEdit:focus{border:2px solid #c98661;} "
        "QTableWidget{background:white;border:1px solid #e2ebe7;border-radius:10px;gridline-color:transparent;selection-background-color:#fffef9;selection-color:#174d3e;} QTableWidget QHeaderView::section{background:#f3f7f5;color:#527067;border:0;border-bottom:1px solid #dfe9e4;padding:10px;font-weight:600;} QTableWidget::item{padding:8px;border:0;} QTableWidget::item:alternate{background:#fbfdfc;}"
    ));
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(30,26,30,26); layout->setSpacing(14);
    auto *titleRow = new QHBoxLayout; auto *titleBox = new QVBoxLayout; m_title = new QLabel(this); m_title->setObjectName("overviewPageTitle"); auto *subtitle = new QLabel(QStringLiteral("点击首页数据卡片进入对应查看页面，库存信息在这里集中呈现"), this); subtitle->setObjectName("overviewPageSubtitle"); titleBox->addWidget(m_title); titleBox->addWidget(subtitle); titleRow->addLayout(titleBox); titleRow->addStretch(); auto *backButton = new QPushButton(QStringLiteral("返回上一页"), this); backButton->setObjectName("backButton"); backButton->setCursor(Qt::PointingHandCursor); backButton->setMinimumHeight(38); titleRow->addWidget(backButton, 0, Qt::AlignTop); layout->addLayout(titleRow);
    auto *toolbar = new QFrame(this); toolbar->setObjectName("overviewToolbar"); auto *toolbarLayout = new QHBoxLayout(toolbar); toolbarLayout->setContentsMargins(14,10,14,10); m_summary = new QLabel(toolbar); m_summary->setObjectName("overviewPageSubtitle"); toolbarLayout->addWidget(m_summary); toolbarLayout->addStretch(); m_restoreButton = new QPushButton(QStringLiteral("恢复选中食材"), toolbar); m_restoreButton->setObjectName("applyDateButton"); toolbarLayout->addWidget(m_restoreButton); auto *dateHint = new QLabel(QStringLiteral("过期范围"), toolbar); dateHint->setObjectName("dateFilterHint"); toolbarLayout->addWidget(dateHint); m_startDate = new QDateEdit(toolbar); m_startDate->setCalendarPopup(true); m_startDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd")); toolbarLayout->addWidget(m_startDate); m_dateSeparator = new QLabel(QStringLiteral("至"), toolbar); toolbarLayout->addWidget(m_dateSeparator); m_endDate = new QDateEdit(toolbar); m_endDate->setCalendarPopup(true); m_endDate->setDisplayFormat(QStringLiteral("yyyy-MM-dd")); toolbarLayout->addWidget(m_endDate); m_applyDateButton = new QPushButton(QStringLiteral("应用"), toolbar); m_applyDateButton->setObjectName("applyDateButton"); toolbarLayout->addWidget(m_applyDateButton); layout->addWidget(toolbar);
    m_table = new QTableWidget(this); m_table->setColumnCount(7); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"),QStringLiteral("分类"),QStringLiteral("数量"),QStringLiteral("单位"),QStringLiteral("保质期"),QStringLiteral("状态"),QStringLiteral("编号")}); m_table->setColumnHidden(6, true); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->setAlternatingRowColors(true); m_table->setShowGrid(false); m_table->setFocusPolicy(Qt::NoFocus); m_table->verticalHeader()->setVisible(false); m_table->verticalHeader()->setDefaultSectionSize(44); m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); layout->addWidget(m_table,1);
    connect(m_applyDateButton, &QPushButton::clicked, this, [this] { if (m_startDate->date() > m_endDate->date()) { const QDate end = m_endDate->date(); m_endDate->setDate(m_startDate->date()); m_startDate->setDate(end); } refreshData(); });
    connect(backButton, &QPushButton::clicked, this, &InventoryOverviewPage::backRequested);
    connect(m_restoreButton, &QPushButton::clicked, this, [this] {
        const int row = m_table->currentRow();
        if (m_filterType != 4 || row < 0 || !m_table->item(row, 6)) {
            Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请先在回收站选择一条食材记录。"), Feedback::Kind::Warning);
            return;
        }
        QString error;
        if (!DatabaseManager::restoreIngredient(m_table->item(row, 6)->text().toInt(), &error)) {
            Feedback::show(this, QStringLiteral("恢复失败"), error, Feedback::Kind::Warning);
            return;
        }
        refreshData();
    });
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
    const QStringList titles = {QStringLiteral("全部库存"),QStringLiteral("临期食材"),QStringLiteral("已过期食材"),QStringLiteral("已用完食材"),QStringLiteral("回收站")}; m_title->setText(titles.value(m_filterType, QStringLiteral("库存查看")));
    const auto items = DatabaseManager::listIngredients({}, m_filterType == 4); const QDate today = QDate::currentDate(); m_table->setRowCount(0); int count=0;
    const QDate rangeStart = m_startDate ? m_startDate->date() : today.addDays(-6); const QDate rangeEnd = m_endDate ? m_endDate->date() : today;
    for(const auto &item:items){if(m_filterType==4&&!item.archived)continue;const int days=today.daysTo(item.expiryDate);const bool expired=item.quantity>0&&days<0;const bool expiring=item.quantity>0&&days>=0&&days<=3;const bool usedUp=item.quantity<=0;const bool expiredInRange=expired&&item.expiryDate>=rangeStart&&item.expiryDate<=rangeEnd;const bool show=m_filterType==4?item.archived:(m_filterType==0||(m_filterType==1&&expiring)||(m_filterType==2&&expiredInRange)||(m_filterType==3&&usedUp));if(!show)continue;const QString status=m_filterType==4?QStringLiteral("已归档"):(usedUp?QStringLiteral("已用完"):(expired?QStringLiteral("已过期"):(expiring?QStringLiteral("临期"):QStringLiteral("正常"))));const int row=m_table->rowCount();m_table->insertRow(row);const QList<QString> values={item.name,item.category,QString::number(item.quantity),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status,QString::number(item.id)};for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col)));if(status==QStringLiteral("临期"))m_table->item(row,5)->setForeground(QColor("#d9822b"));else if(status==QStringLiteral("已过期"))m_table->item(row,5)->setForeground(QColor("#b94a48"));else if(status==QStringLiteral("已用完"))m_table->item(row,5)->setForeground(QColor("#7b8794"));++count;}
    m_summary->setText(count==0?QStringLiteral("当前分类暂无食材"):QStringLiteral("共 %1 条记录 · 数据会随库存变化自动更新").arg(count));
    if(count==0){m_table->setRowCount(1);auto *empty=new QTableWidgetItem(m_filterType==4?QStringLiteral("回收站为空，没有归档的食材"):QStringLiteral("暂无符合条件的库存食材"));empty->setTextAlignment(Qt::AlignCenter);empty->setForeground(QColor("#8b7467"));m_table->setItem(0,0,empty);m_table->setSpan(0,0,1,6);}
}

