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
#include "../ui/feedback.h"

RecordPage::RecordPage(QWidget *parent) : BasePage(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 26, 30, 26);
    layout->setSpacing(14);

    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("消耗记录"), this);
    title->setObjectName("pageTitle");
    auto *subtitle = new QLabel(QStringLiteral("记下用掉的食材，库存会自动更新。"), this);
    subtitle->setObjectName("recordSubtitle");
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox);
    header->addStretch();
    auto *monthLabel = new QLabel(QStringLiteral("本月"), this);
    monthLabel->setObjectName("monthHint");
    m_normalLabel = new QLabel(QStringLiteral("正常 0"), this);
    m_normalLabel->setObjectName("normalStat");
    m_discardLabel = new QLabel(QStringLiteral("丢弃 0"), this);
    m_discardLabel->setObjectName("discardStat");
    header->addWidget(monthLabel);
    header->addWidget(m_normalLabel);
    header->addWidget(m_discardLabel);
    layout->addLayout(header);

    auto *quickCard = new QFrame(this);
    quickCard->setObjectName("quickRecordCard");
    auto *quickLayout = new QHBoxLayout(quickCard);
    quickLayout->setContentsMargins(16, 12, 16, 12);
    quickLayout->setSpacing(10);
    auto *quickTitle = new QLabel(QStringLiteral("快速记一笔"), quickCard);
    quickTitle->setObjectName("quickTitle");
    quickLayout->addWidget(quickTitle);
    quickLayout->addSpacing(8);
    m_ingredientCombo = new QComboBox(quickCard);
    m_ingredientCombo->setMinimumWidth(260);
    quickLayout->addWidget(m_ingredientCombo, 1);
    auto *quantityLabel = new QLabel(QStringLiteral("数量"), quickCard);
    quantityLabel->setObjectName("formHint");
    quickLayout->addWidget(quantityLabel);
    m_quantitySpin = new QDoubleSpinBox(quickCard);
    m_quantitySpin->setRange(0.001, 99999);
    m_quantitySpin->setDecimals(3);
    m_quantitySpin->setSingleStep(0.1);
    m_quantitySpin->setValue(1);
    m_quantitySpin->setFixedWidth(128);
    quickLayout->addWidget(m_quantitySpin);
    m_useButton = new QPushButton(QStringLiteral("已吃完 / 用掉"), quickCard);
    m_useButton->setObjectName("recordUseButton");
    m_discardButton = new QPushButton(QStringLiteral("丢弃"), quickCard);
    m_discardButton->setObjectName("recordDiscardButton");
    quickLayout->addWidget(m_useButton);
    quickLayout->addWidget(m_discardButton);
    layout->addWidget(quickCard);

    auto *historyBar = new QFrame(this);
    historyBar->setObjectName("historyBar");
    auto *historyLayout = new QHBoxLayout(historyBar);
    historyLayout->setContentsMargins(14, 8, 14, 8);
    historyLayout->setSpacing(9);
    auto *historyTitle = new QLabel(QStringLiteral("记录历史"), historyBar);
    historyTitle->setObjectName("historyTitle");
    historyLayout->addWidget(historyTitle);
    historyLayout->addSpacing(14);
    m_filterCombo = new QComboBox(historyBar);
    m_filterCombo->addItems({QStringLiteral("全部类型"), QStringLiteral("正常消耗"), QStringLiteral("丢弃")});
    m_timeFilter = new QComboBox(historyBar);
    m_timeFilter->addItems({QStringLiteral("全部时间"), QStringLiteral("今天"), QStringLiteral("近 7 天"), QStringLiteral("本月")});
    historyLayout->addWidget(m_filterCombo);
    historyLayout->addWidget(m_timeFilter);
    historyLayout->addStretch();
    auto *exportButton = new QPushButton(QStringLiteral("导出"), historyBar);
    exportButton->setObjectName("recordExportButton");
    historyLayout->addWidget(exportButton);
    layout->addWidget(historyBar);

    m_table = new QTableWidget(this);
    m_table->setObjectName("recordTable");
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("食材"), QStringLiteral("数量"), QStringLiteral("单位"), QStringLiteral("方式")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(44);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(m_table, 1);

    setStyleSheet(QStringLiteral(
        "QLabel#recordSubtitle{color:#8b7467;font-size:13px;} QLabel#monthHint{color:#8b7467;font-size:12px;padding-right:2px;} "
        "QLabel#normalStat{background:#edf8f3;color:#2f8069;border-radius:14px;padding:6px 11px;font-weight:700;} QLabel#discardStat{background:#fff2f0;color:#b94a48;border-radius:14px;padding:6px 11px;font-weight:700;} "
        "QFrame#quickRecordCard{background:#ffffff;border:1px solid #ead9cb;border-radius:12px;} QLabel#quickTitle{color:#704a3c;font-size:15px;font-weight:700;} QLabel#formHint{color:#8b7467;font-size:12px;} "
        "QFrame#historyBar{background:#fffef9;border:1px solid #ead9cb;border-radius:10px;} QLabel#historyTitle{color:#704a3c;font-size:15px;font-weight:700;} "
        "QComboBox,QDoubleSpinBox{background:#ffffff;border:1px solid #d7e2dd;border-radius:7px;padding:7px 10px;min-height:18px;color:#253b34;} QComboBox:focus,QDoubleSpinBox:focus{border:2px solid #86c5b7;} "
        "QPushButton#recordUseButton{background:#8a5a44;color:white;border:0;border-radius:8px;padding:9px 16px;font-weight:600;} QPushButton#recordUseButton:hover{background:#287d67;} "
        "QPushButton#recordDiscardButton{background:#fff0ef;color:#b94a48;border:1px solid #f2c4c1;border-radius:8px;padding:8px 14px;} QPushButton#recordDiscardButton:hover{background:#ffe2df;} "
        "QPushButton#recordExportButton{background:#fffef9;color:#8a5a44;border:1px solid #d8e5d2;border-radius:8px;padding:7px 16px;} "
        "QTableWidget#recordTable{background:white;border:1px solid #e2ebe7;border-radius:10px;gridline-color:transparent;selection-background-color:#fffef9;selection-color:#174d3e;} QTableWidget#recordTable QHeaderView::section{background:#f3f7f5;color:#527067;border:0;border-bottom:1px solid #dfe9e4;padding:10px;font-weight:600;} QTableWidget#recordTable::item{padding:8px;border:0;} QTableWidget#recordTable::item:alternate{background:#fbfdfc;}"
    ));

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
        m_ingredientCombo->addItem(QStringLiteral("%1 · 剩余 %2 %3").arg(item.name).arg(item.quantity).arg(item.unit), item.id);
        m_ingredientCombo->setItemData(m_ingredientCombo->count() - 1, item.quantity, Qt::UserRole + 1);
    }
    const int oldIndex = m_ingredientCombo->findData(oldId);
    if (oldIndex >= 0) m_ingredientCombo->setCurrentIndex(oldIndex);
    m_ingredientCombo->blockSignals(false);
    syncIngredientQuantityLimit();

    const auto records = DatabaseManager::listConsumptionRecords();
    const QDate today = QDate::currentDate();
    int normal = 0, discarded = 0;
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
        const QList<QString> values = {record.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")), record.ingredientName, QString::number(record.quantity), record.unit, record.type};
        for (int column = 0; column < values.size(); ++column) m_table->setItem(row, column, new QTableWidgetItem(values.at(column)));
    }
    if (m_table->rowCount() == 0) {
        m_table->setRowCount(1);
        auto *empty = new QTableWidgetItem(QStringLiteral("还没有记录，使用上方的“快速记一笔”即可更新库存。"));
        empty->setTextAlignment(Qt::AlignCenter);
        empty->setForeground(QColor("#8b7467"));
        m_table->setItem(0, 0, empty);
        m_table->setSpan(0, 0, 1, 5);
    }
    m_normalLabel->setText(QStringLiteral("正常 %1").arg(normal));
    m_discardLabel->setText(QStringLiteral("丢弃 %1").arg(discarded));
}

void RecordPage::syncIngredientQuantityLimit() {
    const bool hasIngredient = m_ingredientCombo && m_ingredientCombo->currentIndex() >= 0;
    const double available = hasIngredient ? m_ingredientCombo->currentData(Qt::UserRole + 1).toDouble() : 0;
    if (m_quantitySpin) {
        m_quantitySpin->setMaximum(qMax(0.001, available));
        m_quantitySpin->setValue(hasIngredient ? qMin(qMax(0.001, m_quantitySpin->value()), available) : 1);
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
