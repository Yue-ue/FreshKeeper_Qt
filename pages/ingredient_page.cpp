#include "ingredient_page.h"
#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QVBoxLayout>
#include "../database/database_manager.h"

IngredientPage::IngredientPage(QWidget *parent) : BasePage(parent) { buildUi(); refreshData(); }

void IngredientPage::buildUi() {
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(30, 26, 30, 26);
    auto *title = new QLabel(QStringLiteral("食材管理"), this); title->setObjectName("pageTitle"); layout->addWidget(title);
    auto *form = new QFormLayout; form->setVerticalSpacing(8); form->setHorizontalSpacing(16);
    m_nameEdit = new QLineEdit(this); m_nameEdit->setPlaceholderText(QStringLiteral("例如：西红柿"));
    m_categoryCombo = new QComboBox(this); m_categoryCombo->addItems({QStringLiteral("蔬菜"), QStringLiteral("水果"), QStringLiteral("肉蛋奶"), QStringLiteral("主食"), QStringLiteral("调味品"), QStringLiteral("其他")}); m_categoryCombo->setEditable(true);
    m_quantitySpin = new QDoubleSpinBox(this); m_quantitySpin->setRange(0.01, 99999.0); m_quantitySpin->setDecimals(2); m_quantitySpin->setValue(1.0);
    m_unitCombo = new QComboBox(this); m_unitCombo->addItems({QStringLiteral("个"), QStringLiteral("斤"), QStringLiteral("克"), QStringLiteral("千克"), QStringLiteral("袋"), QStringLiteral("盒"), QStringLiteral("瓶")});
    m_expiryEdit = new QDateEdit(QDate::currentDate().addDays(7), this); m_expiryEdit->setCalendarPopup(true); m_expiryEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    form->addRow(QStringLiteral("名称"), m_nameEdit); form->addRow(QStringLiteral("分类"), m_categoryCombo); form->addRow(QStringLiteral("数量"), m_quantitySpin); form->addRow(QStringLiteral("单位"), m_unitCombo); form->addRow(QStringLiteral("保质期至"), m_expiryEdit);
    auto *saveButton = new QPushButton(QStringLiteral("保存食材"), this); auto *resetButton = new QPushButton(QStringLiteral("清空"), this); auto *deleteButton = new QPushButton(QStringLiteral("删除选中"), this);
    auto *buttons = new QHBoxLayout; buttons->addWidget(saveButton); buttons->addWidget(resetButton); buttons->addWidget(deleteButton); buttons->addStretch(); form->addRow(buttons); layout->addLayout(form);
    auto *search = new QHBoxLayout; search->addWidget(new QLabel(QStringLiteral("搜索食材："), this)); m_searchEdit = new QLineEdit(this); m_searchEdit->setPlaceholderText(QStringLiteral("输入名称进行筛选")); search->addWidget(m_searchEdit); search->addWidget(new QLabel(QStringLiteral("分类："), this)); m_categoryFilter = new QComboBox(this); m_categoryFilter->addItems({QStringLiteral("全部"),QStringLiteral("蔬菜"),QStringLiteral("水果"),QStringLiteral("肉蛋奶"),QStringLiteral("主食"),QStringLiteral("调味品"),QStringLiteral("其他")}); search->addWidget(m_categoryFilter); auto *exportButton=new QPushButton(QStringLiteral("导出库存"),this); exportButton->setObjectName("secondaryButton"); search->addWidget(exportButton); layout->addLayout(search);
    m_table = new QTableWidget(this); m_table->setColumnCount(7); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"), QStringLiteral("分类"), QStringLiteral("数量"), QStringLiteral("单位"), QStringLiteral("保质期"), QStringLiteral("状态"), QStringLiteral("编号")}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setSelectionMode(QAbstractItemView::SingleSelection); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); m_table->setColumnHidden(6, true); layout->addWidget(m_table, 1);
    connect(saveButton, &QPushButton::clicked, this, [this] { if (m_nameEdit->text().trimmed().isEmpty()) { showError(QStringLiteral("请输入食材名称")); return; } Ingredient item; item.id=m_editingId; item.name=m_nameEdit->text(); item.category=m_categoryCombo->currentText(); item.quantity=m_quantitySpin->value(); item.unit=m_unitCombo->currentText(); item.expiryDate=m_expiryEdit->date(); QString error; const bool ok=m_editingId<0 ? DatabaseManager::addIngredient(item,&error) : DatabaseManager::updateIngredient(item,&error); if(!ok){showError(error);return;} clearForm(); refreshData(); });
    connect(resetButton, &QPushButton::clicked, this, &IngredientPage::clearForm);
    connect(deleteButton, &QPushButton::clicked, this, [this] { const int row=m_table->currentRow(); if(row<0){showError(QStringLiteral("请先选择要删除的食材"));return;} if(QMessageBox::question(this,QStringLiteral("确认删除"),QStringLiteral("确定删除选中的食材吗？"))!=QMessageBox::Yes)return; QString error; if(!DatabaseManager::removeIngredient(m_table->item(row,6)->text().toInt(),&error)){showError(error);return;} clearForm(); refreshData(); });
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this] { refreshData(); });
    connect(m_categoryFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    connect(exportButton, &QPushButton::clicked, this, &IngredientPage::exportInventory);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { loadSelectedRow(row); });
}

void IngredientPage::refreshData() { if(!m_table)return; const auto items=DatabaseManager::listIngredients(m_searchEdit?m_searchEdit->text():QString()); const QString category=m_categoryFilter?m_categoryFilter->currentText():QStringLiteral("全部"); m_table->setRowCount(0); const QDate today=QDate::currentDate(); for(const Ingredient &item:items){if(category!=QStringLiteral("全部")&&item.category!=category)continue;const int row=m_table->rowCount();m_table->insertRow(row);const int days=today.daysTo(item.expiryDate);const QString status=item.quantity<=0?QStringLiteral("已用完"):(days<0?QStringLiteral("已过期"):(days<=3?QStringLiteral("临期"):QStringLiteral("正常")));const QList<QString> values={item.name,item.category,QString::number(item.quantity,'f',2),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status,QString::number(item.id)};for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col)));if(status!=QStringLiteral("正常")){const QColor color=status==QStringLiteral("已过期")?Qt::red:(status==QStringLiteral("已用完")?QColor("#777"):QColor("#d9822b"));m_table->item(row,5)->setForeground(color);}} }
void IngredientPage::clearForm() { m_editingId=-1; m_nameEdit->clear(); m_quantitySpin->setValue(1.0); m_expiryEdit->setDate(QDate::currentDate().addDays(7)); }
void IngredientPage::loadSelectedRow(int row) { m_editingId=m_table->item(row,6)->text().toInt();m_nameEdit->setText(m_table->item(row,0)->text());m_categoryCombo->setCurrentText(m_table->item(row,1)->text());m_quantitySpin->setValue(m_table->item(row,2)->text().toDouble());m_unitCombo->setCurrentText(m_table->item(row,3)->text());m_expiryEdit->setDate(QDate::fromString(m_table->item(row,4)->text(),QStringLiteral("yyyy-MM-dd"))); }
void IngredientPage::showError(const QString &message) { QMessageBox::warning(this,QStringLiteral("操作失败"),message.isEmpty()?QStringLiteral("数据库操作失败"):message); }
void IngredientPage::exportInventory() { const QString path=QFileDialog::getSaveFileName(this,QStringLiteral("导出库存"),QStringLiteral("鲜存管家_库存.csv"),QStringLiteral("CSV 文件 (*.csv)")); if(path.isEmpty())return; QFile file(path); if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){showError(QStringLiteral("无法写入文件"));return;} file.write("\xEF\xBB\xBF"); QTextStream out(&file); out<<QStringLiteral("名称,分类,数量,单位,保质期,状态\n"); const QDate today=QDate::currentDate(); for(const auto &item:DatabaseManager::listIngredients()){const int days=today.daysTo(item.expiryDate);const QString status=item.quantity<=0?QStringLiteral("已用完"):(days<0?QStringLiteral("已过期"):(days<=3?QStringLiteral("临期"):QStringLiteral("正常")));out<<item.name<<','<<item.category<<','<<item.quantity<<','<<item.unit<<','<<item.expiryDate.toString(QStringLiteral("yyyy-MM-dd"))<<','<<status<<'\n';} file.close(); QMessageBox::information(this,QStringLiteral("导出成功"),QStringLiteral("库存数据已导出。")); }
