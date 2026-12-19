#include "record_page.h"

#include <QAbstractItemView>
#include <QColor>
#include <QDate>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"

RecordPage::RecordPage(QWidget *parent) : BasePage(parent) {
    setObjectName(QStringLiteral("recordPage"));
    auto *layout = contentLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    m_pageTitle = new QLabel(QStringLiteral("消耗记录"), this);
    m_pageTitle->setObjectName("pageTitle");
    header->addWidget(m_pageTitle);
    header->addStretch();
    m_backButton = new QPushButton(QStringLiteral("返回食材库"), this);
    m_backButton->setObjectName("backButton");
    m_backButton->setProperty("role", "soft");
    m_backButton->setCursor(Qt::PointingHandCursor);
    header->addWidget(m_backButton);
    layout->addLayout(header);

    auto *historyCard = new QFrame(this);
    historyCard->setObjectName("recordHistoryCard");
    auto *historyLayout = new QVBoxLayout(historyCard);
    historyLayout->setContentsMargins(12, 10, 12, 10);
    historyLayout->setSpacing(8);

    auto *historyBar = new QFrame(historyCard);
    historyBar->setObjectName("historyBar");
    auto *filterLayout = new QHBoxLayout(historyBar);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    auto *listTitle = new QLabel(QStringLiteral("记录列表"), historyBar);
    listTitle->setObjectName("historyTitle");
    filterLayout->addWidget(listTitle);
    filterLayout->addStretch();
    m_timeFilter = new QComboBox(historyBar);
    m_timeFilter->addItems({QStringLiteral("全部时间"), QStringLiteral("今天"), QStringLiteral("近 7 天"), QStringLiteral("本月")});
    m_timeFilter->setFixedHeight(32);
    m_timeFilter->setAccessibleName(QStringLiteral("按时间筛选记录"));
    filterLayout->addWidget(m_timeFilter);
    historyLayout->addWidget(historyBar);

    m_table = new QTableWidget(historyCard);
    m_table->setObjectName("recordTable");
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("食材"), QStringLiteral("数量"), QStringLiteral("类型")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(false);
    m_table->setWordWrap(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(42);
    m_table->setMinimumHeight(180);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    historyLayout->addWidget(m_table, 1);

    m_recordCount = new QLabel(historyCard);
    m_recordCount->setObjectName("recordStockHint");
    historyLayout->addWidget(m_recordCount);
    layout->addWidget(historyCard, 1);

    connect(m_backButton, &QPushButton::clicked, this, &RecordPage::backToFoodLibraryRequested);
    connect(m_timeFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    refreshData();
}

void RecordPage::setRecordMode(bool discarded) {
    m_discardMode = discarded;
    if (m_pageTitle) m_pageTitle->setText(pageTitle());
    refreshData();
}

QString RecordPage::pageTitle() const {
    return m_discardMode ? QStringLiteral("丢弃记录") : QStringLiteral("消耗记录");
}

void RecordPage::refreshData() {
    if (!m_table || !m_timeFilter) return;

    const QString requiredType = m_discardMode ? QStringLiteral("丢弃") : QStringLiteral("正常消耗");
    const QString timeRange = m_timeFilter->currentText();
    const QDate today = QDate::currentDate();
    m_table->clearSpans();
    m_table->setRowCount(0);

    const auto records = DatabaseManager::listConsumptionRecords();
    for (const auto &record : records) {
        if (record.type != requiredType) continue;
        const QDate recordDate = record.recordTime.toLocalTime().date();
        if (timeRange == QStringLiteral("今天") && recordDate != today) continue;
        if (timeRange == QStringLiteral("近 7 天") && (recordDate < today.addDays(-6) || recordDate > today)) continue;
        if (timeRange == QStringLiteral("本月") && (recordDate.year() != today.year() || recordDate.month() != today.month())) continue;

        const int row = m_table->rowCount();
        m_table->insertRow(row);
        const QString timeFormat = recordDate.year() == today.year()
            ? QStringLiteral("MM月dd日 HH:mm")
            : QStringLiteral("yyyy-MM-dd HH:mm");
        const QString amount = QStringLiteral("%1 %2").arg(QString::number(record.quantity, 'g', 12), record.unit);
        const QList<QString> values = {record.recordTime.toLocalTime().toString(timeFormat), record.ingredientName, amount, record.type};
        for (int column = 0; column < values.size(); ++column)
            m_table->setItem(row, column, new QTableWidgetItem(values.at(column)));
        m_table->item(row, 0)->setToolTip(record.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        m_table->item(row, 2)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }

    const int count = m_table->rowCount();
    m_recordCount->setText(QStringLiteral("共 %1 条记录 · 按时间倒序显示").arg(count));
    if (count == 0) {
        m_table->setRowCount(1);
        auto *empty = new QTableWidgetItem(m_discardMode
            ? QStringLiteral("暂无丢弃记录")
            : QStringLiteral("暂无消耗记录"));
        empty->setTextAlignment(Qt::AlignCenter);
        empty->setForeground(QColor("#8B7460"));
        m_table->setItem(0, 0, empty);
        m_table->setSpan(0, 0, 1, 4);
    }
}
