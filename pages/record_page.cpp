#include "record_page.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/ornament.h"
#include "../ui/feedback.h"

RecordPage::RecordPage(QWidget *parent) : BasePage(parent) {
    setObjectName(QStringLiteral("recordPage"));
    auto *layout = contentLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("消耗记录"), this);
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel(QStringLiteral("记下每一次使用，让库存更准确"), this);
    subtitle->setObjectName("recordSubtitle");
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox);
    header->addStretch();
    m_normalLabel = new QLabel(QStringLiteral("正常 0"), this);
    m_normalLabel->setObjectName("normalStat");
    m_discardLabel = new QLabel(QStringLiteral("丢弃 0"), this);
    m_discardLabel->setObjectName("discardStat");
    header->addWidget(m_normalLabel);
    header->addWidget(m_discardLabel);
    layout->addLayout(header);

    auto *quickCard = new QFrame(this);
    quickCard->setObjectName("quickRecordCard");
    auto *quickLayout = new QVBoxLayout(quickCard);
    quickLayout->setContentsMargins(14, 12, 14, 12);
    quickLayout->setSpacing(8);
    auto *quickHead = new QHBoxLayout;
    quickHead->setSpacing(8);
    auto *quickTitle = new QLabel(QStringLiteral("快速记一笔"), quickCard);
    quickTitle->setObjectName("quickTitle");
    quickHead->addWidget(quickTitle);
    quickHead->addStretch();
    quickLayout->addLayout(quickHead);

    auto *quickRow = new QHBoxLayout;
    quickRow->setSpacing(8);
    quickRow->addWidget(new QLabel(QStringLiteral("食材"), quickCard));
    m_ingredientCombo = new QComboBox(quickCard);
    m_ingredientCombo->setMinimumWidth(105);
    m_ingredientCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_ingredientCombo->setMinimumContentsLength(5);
    m_ingredientCombo->setAccessibleName(QStringLiteral("选择消耗的食材"));
    quickRow->addWidget(m_ingredientCombo, 1);
    auto *quantityLabel = new QLabel(QStringLiteral("数量"), quickCard);
    quantityLabel->setObjectName("formHint");
    quickRow->addWidget(quantityLabel);
    m_quantitySpin = new QDoubleSpinBox(quickCard);
    m_quantitySpin->setRange(0.001, 99999);
    m_quantitySpin->setDecimals(3);
    m_quantitySpin->setSingleStep(0.1);
    m_quantitySpin->setValue(1);
    m_quantitySpin->setFixedWidth(86);
    m_quantitySpin->setAccessibleName(QStringLiteral("消耗数量"));
    quickRow->addWidget(m_quantitySpin);
    m_unitLabel = new QLabel(quickCard);
    m_unitLabel->setMinimumWidth(14);
    quickRow->addWidget(m_unitLabel);
    m_useButton = new QPushButton(QStringLiteral("记录用掉"), quickCard);
    m_useButton->setObjectName("recordUseButton");
    
    m_discardButton = new QPushButton(QStringLiteral("记录丢弃"), quickCard);
    m_discardButton->setObjectName("recordDiscardButton");
    
    quickRow->addWidget(m_useButton);
    quickRow->addWidget(m_discardButton);
    quickLayout->addLayout(quickRow);
    m_stockHint = new QLabel(quickCard);
    m_stockHint->setObjectName("recordStockHint");
    quickLayout->addWidget(m_stockHint);
    for (QWidget *control : QList<QWidget *>{m_ingredientCombo, m_quantitySpin, m_useButton, m_discardButton}) control->setFixedHeight(34);
    layout->addWidget(quickCard);

    auto *historyCard = new QFrame(this);
    historyCard->setObjectName("recordHistoryCard");
    auto *historyCardLayout = new QVBoxLayout(historyCard);
    historyCardLayout->setContentsMargins(12, 10, 12, 10);
    historyCardLayout->setSpacing(10);
    auto *historyBar = new QFrame(historyCard);
    historyBar->setObjectName("historyBar");
    auto *historyLayout = new QHBoxLayout(historyBar);
    historyLayout->setContentsMargins(0, 0, 0, 0);
    historyLayout->setSpacing(8);
    auto *historyTitle = new QLabel(QStringLiteral("记录历史"), historyBar);
    historyTitle->setObjectName("historyTitle");
    historyLayout->addWidget(historyTitle);
    historyLayout->addStretch();
    m_filterCombo = new QComboBox(historyBar);
    m_filterCombo->addItems({QStringLiteral("全部类型"), QStringLiteral("正常消耗"), QStringLiteral("丢弃")});
    m_timeFilter = new QComboBox(historyBar);
    m_timeFilter->addItems({QStringLiteral("全部时间"), QStringLiteral("今天"), QStringLiteral("近 7 天"), QStringLiteral("本月")});
    historyLayout->addWidget(m_filterCombo);
    historyLayout->addWidget(m_timeFilter);
    auto *exportButton = new QPushButton(QStringLiteral("导出记录"), historyBar);
    exportButton->setObjectName("recordExportButton");
    historyLayout->addWidget(exportButton);
    historyCardLayout->addWidget(historyBar);
    for (QWidget *control : QList<QWidget *>{m_filterCombo, m_timeFilter, exportButton}) control->setFixedHeight(32);

    m_table = new QTableWidget(this);
    m_table->setObjectName("recordTable");
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("食材"), QStringLiteral("数量"), QStringLiteral("方式")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(false);
    m_table->setWordWrap(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(42);
    m_table->setMinimumHeight(140);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    historyCardLayout->addWidget(m_table, 1);
    m_recordCount = new QLabel(historyCard);
    m_recordCount->setObjectName("recordStockHint");
    historyCardLayout->addWidget(m_recordCount);
    layout->addWidget(historyCard, 1);

    connect(m_useButton, &QPushButton::clicked, this, [this] { makeRecord(QStringLiteral("正常消耗")); });
    connect(m_discardButton, &QPushButton::clicked, this, [this] { makeRecord(QStringLiteral("丢弃")); });
    connect(m_ingredientCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { syncIngredientQuantityLimit(); });
    connect(m_filterCombo, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    connect(m_timeFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    connect(exportButton, &QPushButton::clicked, this, &RecordPage::exportRecords);
    refreshData();
}

void RecordPage::refreshData() {
    if (!m_ingredientCombo || !m_table) return;
    const int oldId = m_ingredientCombo->currentData().toInt();
    m_ingredientCombo->blockSignals(true);
    m_ingredientCombo->clear();
    for (const auto &item : DatabaseManager::listIngredients()) {
        if (item.quantity <= 0) continue;
        m_ingredientCombo->addItem(item.name, item.id);
        m_ingredientCombo->setItemData(m_ingredientCombo->count() - 1, item.quantity, Qt::UserRole + 1);
        m_ingredientCombo->setItemData(m_ingredientCombo->count() - 1, item.unit, Qt::UserRole + 2);
    }
    const int oldIndex = m_ingredientCombo->findData(oldId);
    if (oldIndex >= 0) m_ingredientCombo->setCurrentIndex(oldIndex);
    m_ingredientCombo->blockSignals(false);
    syncIngredientQuantityLimit();

    const auto records = DatabaseManager::listConsumptionRecords();
    const QDate today = QDate::currentDate();
    int normal = 0, discarded = 0;
    m_table->clearSpans();
    m_table->setRowCount(0);
    for (const auto &record : records) {
        const QDate recordDate = record.recordTime.toLocalTime().date();
        if (recordDate.year() == today.year() && recordDate.month() == today.month()) record.type == QStringLiteral("正常消耗") ? ++normal : ++discarded;
        bool inRange = true;
        if (m_timeFilter->currentText() == QStringLiteral("今天")) inRange = recordDate == today;
        else if (m_timeFilter->currentText() == QStringLiteral("近 7 天")) inRange = recordDate >= today.addDays(-6);
        else if (m_timeFilter->currentText() == QStringLiteral("本月")) inRange = recordDate.year() == today.year() && recordDate.month() == today.month();
        if (!inRange || (m_filterCombo->currentText() != QStringLiteral("全部类型") && record.type != m_filterCombo->currentText())) continue;
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        const QString timeFormat = recordDate.year() == today.year() ? QStringLiteral("MM月dd日 HH:mm") : QStringLiteral("yyyy-MM-dd HH:mm");
        const QList<QString> values = {record.recordTime.toLocalTime().toString(timeFormat), record.ingredientName, QStringLiteral("%1 %2").arg(QString::number(record.quantity, 'g', 12), record.unit), record.type};
        for (int column = 0; column < values.size(); ++column) m_table->setItem(row, column, new QTableWidgetItem(values.at(column)));
        m_table->item(row, 0)->setToolTip(record.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        m_table->item(row, 2)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto *badgeContainer = new QWidget(m_table);
        auto *badgeLayout = new QHBoxLayout(badgeContainer);
        badgeLayout->setContentsMargins(6, 6, 6, 6);
        const QString badgeText = record.type == QStringLiteral("正常消耗") ? QStringLiteral("正常") : QStringLiteral("丢弃");
        auto *badge = new QLabel(badgeText, badgeContainer);
        badge->setObjectName(record.type == QStringLiteral("丢弃") ? "recordDiscardBadge" : "recordNormalBadge");
        badge->setAlignment(Qt::AlignCenter);
        badgeLayout->addWidget(badge);
        m_table->setCellWidget(row, 3, badgeContainer);
    }
    m_recordCount->setText(QStringLiteral("共 %1 条记录 · 按时间倒序显示").arg(m_table->rowCount()));
    if (m_table->rowCount() == 0) {
        m_table->setRowCount(1);
        auto *empty = new QTableWidgetItem(QStringLiteral("还没有记录，使用上方的“快速记一笔”即可更新库存。"));
        empty->setTextAlignment(Qt::AlignCenter);
        empty->setForeground(QColor("#8B7460"));
        m_table->setItem(0, 0, empty);
        m_table->setSpan(0, 0, 1, 4);
    }
    m_normalLabel->setText(QStringLiteral("本月正常 %1").arg(normal));
    m_discardLabel->setText(QStringLiteral("本月丢弃 %1").arg(discarded));
}

void RecordPage::syncIngredientQuantityLimit() {
    const bool hasIngredient = m_ingredientCombo && m_ingredientCombo->currentIndex() >= 0;
    const double available = hasIngredient ? m_ingredientCombo->currentData(Qt::UserRole + 1).toDouble() : 0.0;
    const QString unit = hasIngredient ? m_ingredientCombo->currentData(Qt::UserRole + 2).toString() : QString();
    if (m_unitLabel) m_unitLabel->setText(unit);
    if (m_stockHint) m_stockHint->setText(hasIngredient ? QStringLiteral("当前库存 %1 %2 · 记录后自动扣减库存").arg(QString::number(available, 'g', 12), unit) : QStringLiteral("暂无可用食材，请先到食材管理添加库存"));
    m_ingredientCombo->setPlaceholderText(QStringLiteral("暂无可用食材"));
    if (m_quantitySpin) {
        m_quantitySpin->setMaximum(qMax(0.001, available));
        m_quantitySpin->setValue(hasIngredient ? qMin(qMax(0.001, m_quantitySpin->value()), available) : 1.0);
        m_quantitySpin->setEnabled(hasIngredient);
    }
    if (m_useButton) m_useButton->setEnabled(hasIngredient);
    if (m_discardButton) m_discardButton->setEnabled(hasIngredient);
}

void RecordPage::makeRecord(const QString &type) {
    if (m_ingredientCombo->currentIndex() < 0) { Feedback::show(this, QStringLiteral("还没有可记录的食材"), QStringLiteral("请先到食材管理添加库存食材。"), Feedback::Kind::Warning); return; }
    QString error;
    if (!DatabaseManager::recordConsumption(m_ingredientCombo->currentData().toInt(), m_quantitySpin->value(), type, &error)) { Feedback::show(this, QStringLiteral("记录失败"), error, Feedback::Kind::Warning); return; }
    m_quantitySpin->setValue(1);
    refreshData();
}

void RecordPage::exportRecords() {
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出消耗记录"), QStringLiteral("食光里_消耗记录.csv"), QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) { Feedback::show(this, QStringLiteral("导出失败"), QStringLiteral("无法写入文件"), Feedback::Kind::Warning); return; }
    file.write("\xEF\xBB\xBF");
    QTextStream out(&file);
    out << QStringLiteral("时间,食材,数量,单位,类型\n");
    for (const auto &record : DatabaseManager::listConsumptionRecords()) out << record.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")) << ',' << record.ingredientName << ',' << record.quantity << ',' << record.unit << ',' << record.type << '\n';
    Feedback::show(this, QStringLiteral("导出成功"), QStringLiteral("消耗记录已导出。"), Feedback::Kind::Success);
}
