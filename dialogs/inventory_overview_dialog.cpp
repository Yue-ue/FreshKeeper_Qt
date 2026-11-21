#include "inventory_overview_dialog.h"

#include <QAbstractItemView>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"

InventoryOverviewDialog::InventoryOverviewDialog(int filterType, QWidget *parent)
    : QDialog(parent), m_filterType(filterType) {
    const QStringList titles = {QStringLiteral("全部库存"), QStringLiteral("临期食材"), QStringLiteral("已过期食材"), QStringLiteral("已用完食材")};
    setWindowTitle(titles.value(filterType, QStringLiteral("库存查看")));
    resize(820, 560);
    setStyleSheet(QStringLiteral(
        "QDialog{background:#f7faf8;} QLabel#overviewTitle{color:#175c4b;font-size:24px;font-weight:700;} QLabel#overviewSummary{color:#71827c;font-size:13px;} "
        "QFrame#overviewCard{background:white;border:1px solid #e3ece7;border-radius:14px;} QPushButton{background:#176451;color:white;border:0;border-radius:8px;padding:8px 22px;} QPushButton:hover{background:#287d67;} "
        "QTableWidget{background:white;border:1px solid #e2ebe7;border-radius:10px;gridline-color:transparent;selection-background-color:#dcefe7;selection-color:#174d3e;} QTableWidget QHeaderView::section{background:#f3f7f5;color:#527067;border:0;border-bottom:1px solid #dfe9e4;padding:10px;font-weight:600;} QTableWidget::item{padding:8px;border:0;} QTableWidget::item:alternate{background:#fbfdfc;}"
    ));
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(22,20,22,20); layout->setSpacing(12);
    auto *title = new QLabel(titles.value(filterType, QStringLiteral("库存查看")), this); title->setObjectName("overviewTitle"); layout->addWidget(title);
    m_summary = new QLabel(this); m_summary->setObjectName("overviewSummary"); layout->addWidget(m_summary);
    auto *card = new QFrame(this); card->setObjectName("overviewCard"); auto *cardLayout = new QVBoxLayout(card); cardLayout->setContentsMargins(10,10,10,10);
    m_table = new QTableWidget(card); m_table->setColumnCount(6); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"),QStringLiteral("分类"),QStringLiteral("数量"),QStringLiteral("单位"),QStringLiteral("保质期"),QStringLiteral("状态")}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->setAlternatingRowColors(true); m_table->setShowGrid(false); m_table->setFocusPolicy(Qt::NoFocus); m_table->verticalHeader()->setVisible(false); m_table->verticalHeader()->setDefaultSectionSize(42); m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); cardLayout->addWidget(m_table); layout->addWidget(card,1);
    auto *bottom = new QHBoxLayout; bottom->addStretch(); auto *close = new QPushButton(QStringLiteral("关闭"), this); bottom->addWidget(close); layout->addLayout(bottom); connect(close,&QPushButton::clicked,this,&QDialog::accept);
    loadData();
}

void InventoryOverviewDialog::loadData() {
    const auto items = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate(); m_table->setRowCount(0); int count = 0;
    for (const auto &item : items) {
        const int days = today.daysTo(item.expiryDate); const bool expired = item.quantity > 0 && days < 0; const bool expiring = item.quantity > 0 && days >= 0 && days <= 3; const bool usedUp = item.quantity <= 0;
        const bool show = m_filterType == 0 || (m_filterType == 1 && expiring) || (m_filterType == 2 && expired) || (m_filterType == 3 && usedUp); if (!show) continue;
        const QString status = usedUp ? QStringLiteral("已用完") : (expired ? QStringLiteral("已过期") : (expiring ? QStringLiteral("临期") : QStringLiteral("正常")));
        const int row = m_table->rowCount(); m_table->insertRow(row); const QList<QString> values = {item.name,item.category,QString::number(item.quantity),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status}; for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col))); if(status==QStringLiteral("临期"))m_table->item(row,5)->setForeground(QColor("#d9822b")); else if(status==QStringLiteral("已过期"))m_table->item(row,5)->setForeground(QColor("#b94a48")); else if(status==QStringLiteral("已用完"))m_table->item(row,5)->setForeground(QColor("#7b8794")); ++count;
    }
    m_summary->setText(count == 0 ? QStringLiteral("当前没有符合条件的食材") : QStringLiteral("共找到 %1 条食材记录 · 点击关闭返回首页").arg(count));
    if (count == 0) { m_table->setRowCount(1); auto *empty = new QTableWidgetItem(QStringLiteral("暂无数据")); empty->setTextAlignment(Qt::AlignCenter); empty->setForeground(QColor("#71827c")); m_table->setItem(0,0,empty); m_table->setSpan(0,0,1,6); }
}
