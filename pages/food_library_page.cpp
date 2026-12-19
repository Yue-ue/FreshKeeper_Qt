#include "food_library_page.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../database/database_manager.h"

namespace {
void prepareTable(QTableWidget *table, const QStringList &headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(38);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void showEmptyMessage(QTableWidget *table, const QString &message) {
    table->setRowCount(1);
    auto *item = new QTableWidgetItem(message);
    item->setTextAlignment(Qt::AlignCenter);
    item->setForeground(QColor("#8B7460"));
    table->setItem(0, 0, item);
    table->setSpan(0, 0, 1, table->columnCount());
}
}

FoodLibraryPage::FoodLibraryPage(QWidget *parent) : BasePage(parent) {
    setObjectName(QStringLiteral("foodLibraryPage"));
    auto *layout = contentLayout(false);
    layout->setSpacing(10);

    auto *tabBar = new QHBoxLayout;
    tabBar->setSpacing(10);
    auto *tabGroup = new QButtonGroup(this);
    tabGroup->setExclusive(true);
    const QStringList tabNames = {QStringLiteral("消耗记录"), QStringLiteral("查看库存"), QStringLiteral("丢弃记录")};
    for (int i = 0; i < tabNames.size(); ++i) {
        auto *button = new QPushButton(tabNames.at(i), this);
        button->setObjectName(QStringLiteral("foodLibraryTab"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setFixedHeight(42);
        button->setAccessibleName(tabNames.at(i));
        tabGroup->addButton(button, i);
        tabBar->addWidget(button, 1);
    }
    layout->addLayout(tabBar);

    m_contentStack = new QStackedWidget(this);
    m_contentStack->setObjectName(QStringLiteral("foodLibraryContent"));

    auto *inventoryView = new QWidget(m_contentStack);
    auto *inventoryLayout = new QVBoxLayout(inventoryView);
    inventoryLayout->setContentsMargins(0, 0, 0, 0);
    inventoryLayout->setSpacing(8);
    auto *inventoryHeader = new QHBoxLayout;
    auto *inventoryTitle = new QLabel(QStringLiteral("当前库存"), inventoryView);
    inventoryTitle->setObjectName("historyTitle");
    m_inventoryCount = new QLabel(inventoryView);
    m_inventoryCount->setObjectName("recordStockHint");
    inventoryHeader->addWidget(inventoryTitle);
    inventoryHeader->addStretch();
    inventoryHeader->addWidget(m_inventoryCount);
    inventoryLayout->addLayout(inventoryHeader);
    m_inventoryTable = new QTableWidget(inventoryView);
    m_inventoryTable->setObjectName("foodLibraryInventoryTable");
    prepareTable(m_inventoryTable, {QStringLiteral("名称"), QStringLiteral("分类"), QStringLiteral("数量"), QStringLiteral("单位"), QStringLiteral("保质期"), QStringLiteral("状态")});
    inventoryLayout->addWidget(m_inventoryTable, 1);
    m_contentStack->addWidget(inventoryView);

    auto *consumptionView = createRecordView(QStringLiteral("消耗记录"), &m_consumptionTimeFilter, &m_consumptionTable, &m_consumptionCount);
    m_contentStack->addWidget(consumptionView);
    auto *discardView = createRecordView(QStringLiteral("丢弃记录"), &m_discardTimeFilter, &m_discardTable, &m_discardCount);
    m_contentStack->addWidget(discardView);
    layout->addWidget(m_contentStack, 1);

    connect(tabGroup, &QButtonGroup::idClicked, this, [this](int id) {
        static const int pageForTab[] = {1, 0, 2};
        m_contentStack->setCurrentIndex(pageForTab[id]);
        refreshData();
    });
    connect(m_consumptionTimeFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    connect(m_discardTimeFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    tabGroup->button(0)->setChecked(true);
    m_contentStack->setCurrentIndex(1);
    refreshData();
}

QWidget *FoodLibraryPage::createRecordView(const QString &title, QComboBox **timeFilter,
                                           QTableWidget **table, QLabel **countLabel) {
    auto *view = new QWidget(m_contentStack);
    auto *layout = new QVBoxLayout(view);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *toolbar = new QHBoxLayout;
    auto *titleLabel = new QLabel(title, view);
    titleLabel->setObjectName("historyTitle");
    *countLabel = new QLabel(view);
    (*countLabel)->setObjectName("recordStockHint");
    *timeFilter = new QComboBox(view);
    (*timeFilter)->addItems({QStringLiteral("全部时间"), QStringLiteral("今天"), QStringLiteral("近 7 天"), QStringLiteral("本月")});
    (*timeFilter)->setFixedHeight(34);
    (*timeFilter)->setAccessibleName(QStringLiteral("按时间筛选%1").arg(title));
    toolbar->addWidget(titleLabel);
    toolbar->addStretch();
    toolbar->addWidget(*countLabel);
    toolbar->addWidget(*timeFilter);
    layout->addLayout(toolbar);

    *table = new QTableWidget(view);
    (*table)->setObjectName(QStringLiteral("foodLibraryRecordTable"));
    prepareTable(*table, {QStringLiteral("时间"), QStringLiteral("食材"), QStringLiteral("数量"), QStringLiteral("类型")});
    layout->addWidget(*table, 1);
    return view;
}

void FoodLibraryPage::refreshData() {
    if (!m_contentStack || !m_inventoryTable) return;

    const auto inventory = DatabaseManager::listIngredients();
    m_inventoryTable->clearSpans();
    m_inventoryTable->setRowCount(0);
    const QDate today = QDate::currentDate();
    for (const auto &ingredient : inventory) {
        const int row = m_inventoryTable->rowCount();
        m_inventoryTable->insertRow(row);
        const int days = today.daysTo(ingredient.expiryDate);
        const QString status = ingredient.quantity <= 0 ? QStringLiteral("已用完")
            : (days < 0 ? QStringLiteral("已过期") : (days <= 3 ? QStringLiteral("临期") : QStringLiteral("正常")));
        const QStringList values = {ingredient.name, ingredient.category,
            QString::number(ingredient.quantity, 'g', 12), ingredient.unit,
            ingredient.expiryDate.toString(QStringLiteral("yyyy-MM-dd")), status};
        for (int column = 0; column < values.size(); ++column)
            m_inventoryTable->setItem(row, column, new QTableWidgetItem(values.at(column)));
        if (status == QStringLiteral("已过期")) m_inventoryTable->item(row, 5)->setForeground(QColor("#C4553B"));
        else if (status == QStringLiteral("临期")) m_inventoryTable->item(row, 5)->setForeground(QColor("#C9822B"));
    }
    m_inventoryCount->setText(QStringLiteral("共 %1 种").arg(inventory.size()));
    if (inventory.isEmpty()) showEmptyMessage(m_inventoryTable, QStringLiteral("暂无库存食材"));

    refreshRecordTable(m_consumptionTable, m_consumptionTimeFilter, m_consumptionCount, QStringLiteral("正常消耗"));
    refreshRecordTable(m_discardTable, m_discardTimeFilter, m_discardCount, QStringLiteral("丢弃"));
}

void FoodLibraryPage::refreshRecordTable(QTableWidget *table, QComboBox *timeFilter,
                                         QLabel *countLabel, const QString &recordType) {
    if (!table || !timeFilter || !countLabel) return;
    table->clearSpans();
    table->setRowCount(0);
    const QString range = timeFilter->currentText();
    const QDate today = QDate::currentDate();
    for (const auto &record : DatabaseManager::listConsumptionRecords()) {
        if (record.type != recordType) continue;
        const QDate date = record.recordTime.toLocalTime().date();
        if (range == QStringLiteral("今天") && date != today) continue;
        if (range == QStringLiteral("近 7 天") && (date < today.addDays(-6) || date > today)) continue;
        if (range == QStringLiteral("本月") && (date.year() != today.year() || date.month() != today.month())) continue;

        const int row = table->rowCount();
        table->insertRow(row);
        const QString timeFormat = date.year() == today.year()
            ? QStringLiteral("MM月dd日 HH:mm") : QStringLiteral("yyyy-MM-dd HH:mm");
        const QString amount = QStringLiteral("%1 %2").arg(QString::number(record.quantity, 'g', 12), record.unit);
        const QStringList values = {record.recordTime.toLocalTime().toString(timeFormat), record.ingredientName, amount, record.type};
        for (int column = 0; column < values.size(); ++column)
            table->setItem(row, column, new QTableWidgetItem(values.at(column)));
        table->item(row, 0)->setToolTip(record.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    }
    const int count = table->rowCount();
    countLabel->setText(QStringLiteral("共 %1 条").arg(count));
    if (count == 0) showEmptyMessage(table, recordType == QStringLiteral("丢弃")
        ? QStringLiteral("暂无丢弃记录") : QStringLiteral("暂无消耗记录"));
}
