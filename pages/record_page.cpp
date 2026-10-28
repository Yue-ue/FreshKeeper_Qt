#include "record_page.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include "../database/database_manager.h"

RecordPage::RecordPage(QWidget *parent) : BasePage(parent) {
    auto *layout=new QVBoxLayout(this); layout->setContentsMargins(30,26,30,26); auto *title=new QLabel(QStringLiteral("消耗记录"),this); title->setObjectName("pageTitle"); layout->addWidget(title);
    auto *form=new QFormLayout; m_ingredientCombo=new QComboBox(this); m_quantitySpin=new QDoubleSpinBox(this); m_quantitySpin->setRange(0.01,99999);m_quantitySpin->setDecimals(2);m_quantitySpin->setValue(1); form->addRow(QStringLiteral("选择食材"),m_ingredientCombo);form->addRow(QStringLiteral("数量"),m_quantitySpin);auto *use=new QPushButton(QStringLiteral("记录正常消耗"),this);auto *discard=new QPushButton(QStringLiteral("记录丢弃"),this);auto *buttons=new QHBoxLayout;buttons->addWidget(use);buttons->addWidget(discard);buttons->addStretch();form->addRow(buttons);layout->addLayout(form);
    auto *stats = new QHBoxLayout; m_normalLabel=new QLabel(QStringLiteral("正常消耗：0 次"),this); m_discardLabel=new QLabel(QStringLiteral("丢弃：0 次"),this); m_normalLabel->setStyleSheet(QStringLiteral("color:#3d8b70;font-weight:600;")); m_discardLabel->setStyleSheet(QStringLiteral("color:#c65353;font-weight:600;")); stats->addWidget(m_normalLabel); stats->addSpacing(24); stats->addWidget(m_discardLabel); stats->addStretch(); layout->addLayout(stats);
    auto *filterLayout = new QHBoxLayout; filterLayout->addWidget(new QLabel(QStringLiteral("筛选记录："), this)); m_filterCombo=new QComboBox(this); m_filterCombo->addItems({QStringLiteral("全部"),QStringLiteral("正常消耗"),QStringLiteral("丢弃")}); filterLayout->addWidget(m_filterCombo); filterLayout->addStretch(); layout->addLayout(filterLayout);
    m_table=new QTableWidget(this);m_table->setColumnCount(6);m_table->setHorizontalHeaderLabels({QStringLiteral("时间"),QStringLiteral("食材"),QStringLiteral("数量"),QStringLiteral("单位"),QStringLiteral("类型"),QStringLiteral("编号")});m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);layout->addWidget(m_table,1);
    connect(use,&QPushButton::clicked,this,[this]{makeRecord(QStringLiteral("正常消耗"));});connect(discard,&QPushButton::clicked,this,[this]{makeRecord(QStringLiteral("丢弃"));});connect(m_filterCombo,&QComboBox::currentTextChanged,this,[this]{refreshData();});refreshData();
}
void RecordPage::refreshData(){if(!m_ingredientCombo||!m_table)return;const int old=m_ingredientCombo->currentData().toInt();m_ingredientCombo->clear();for(const auto &item:DatabaseManager::listIngredients()){m_ingredientCombo->addItem(QStringLiteral("%1（剩余 %2 %3）").arg(item.name).arg(item.quantity).arg(item.unit),item.id);}const int idx=m_ingredientCombo->findData(old);if(idx>=0)m_ingredientCombo->setCurrentIndex(idx);const auto records=DatabaseManager::listConsumptionRecords();int normal=0,discard=0;m_table->setRowCount(0);const QString filter=m_filterCombo?m_filterCombo->currentText():QStringLiteral("全部");for(const auto &r:records){if(r.type==QStringLiteral("正常消耗"))++normal;else ++discard;if(filter!=QStringLiteral("全部")&&r.type!=filter)continue;const int row=m_table->rowCount();m_table->insertRow(row);const QList<QString> vals={r.recordTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")),r.ingredientName,QString::number(r.quantity,'f',2),r.unit,r.type,QString::number(r.id)};for(int col=0;col<vals.size();++col)m_table->setItem(row,col,new QTableWidgetItem(vals.at(col)));}if(m_normalLabel)m_normalLabel->setText(QStringLiteral("正常消耗：%1 次").arg(normal));if(m_discardLabel)m_discardLabel->setText(QStringLiteral("丢弃：%1 次").arg(discard));}
void RecordPage::makeRecord(const QString &type){if(m_ingredientCombo->currentIndex()<0){QMessageBox::warning(this,QStringLiteral("提示"),QStringLiteral("当前没有可记录的食材"));return;}QString error;if(!DatabaseManager::recordConsumption(m_ingredientCombo->currentData().toInt(),m_quantitySpin->value(),type,&error)){QMessageBox::warning(this,QStringLiteral("记录失败"),error);return;}m_quantitySpin->setValue(1);refreshData();QMessageBox::information(this,QStringLiteral("已记录"),QStringLiteral("%1记录已保存，库存已更新。 ").arg(type));}
