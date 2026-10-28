#include "recipe_page.h"
#include <QAbstractItemView>
#include <QDate>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include "../database/database_manager.h"

namespace {
struct Need { QString name; double quantity; };
struct SimpleRecipe { QString name; QString description; QString steps; QList<Need> needs; };
QList<SimpleRecipe> recipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("家常快手菜，优先消耗西红柿和鸡蛋"), QStringLiteral("西红柿切块，鸡蛋炒熟后加入西红柿翻炒。"), {{QStringLiteral("西红柿"),2},{QStringLiteral("鸡蛋"),2}}},
            {QStringLiteral("土豆牛肉"), QStringLiteral("适合消耗土豆和牛肉"), QStringLiteral("土豆切块，牛肉焯水后一起炖煮。"), {{QStringLiteral("土豆"),2},{QStringLiteral("牛肉"),1}}},
            {QStringLiteral("蔬菜沙拉"), QStringLiteral("简单健康的蔬菜搭配"), QStringLiteral("将蔬菜洗净切块，加入调味料拌匀。"), {{QStringLiteral("生菜"),1},{QStringLiteral("黄瓜"),1},{QStringLiteral("番茄"),1}}}};
}
}

RecipePage::RecipePage(QWidget *parent) : BasePage(parent) {
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(30,26,30,26);
    auto *title = new QLabel(QStringLiteral("菜谱推荐"), this); title->setObjectName("pageTitle"); layout->addWidget(title);
    auto *hint = new QLabel(QStringLiteral("根据现有库存匹配菜谱，临期食材会获得更高推荐分。双击行可查看做法。"), this); hint->setStyleSheet(QStringLiteral("color:#64746f;")); layout->addWidget(hint);
    m_table = new QTableWidget(this); m_table->setColumnCount(5); m_table->setHorizontalHeaderLabels({QStringLiteral("菜谱"),QStringLiteral("所需食材"),QStringLiteral("库存匹配"),QStringLiteral("推荐分"),QStringLiteral("做法" )}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setSelectionMode(QAbstractItemView::SingleSelection); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); layout->addWidget(m_table,1);
    auto *cook = new QPushButton(QStringLiteral("烹饪选中菜谱（自动扣库存）"), this); layout->addWidget(cook); connect(cook,&QPushButton::clicked,this,&RecipePage::cookSelected); connect(m_table,&QTableWidget::cellDoubleClicked,this,[this](int row,int){QMessageBox::information(this,m_table->item(row,0)->text(),m_table->item(row,4)->text());}); refreshData();
}

void RecipePage::refreshData() {
    if (!m_table) return;
    const auto inventory=DatabaseManager::listIngredients(); m_table->setRowCount(0); const QDate today=QDate::currentDate();
    for (const auto &recipe : recipes()) { int matched=0; int score=0; QStringList needText; for(const auto &need:recipe.needs){needText<<QStringLiteral("%1 %2").arg(need.name).arg(need.quantity);for(const auto &item:inventory)if(item.name==need.name&&item.quantity>=need.quantity){++matched;const int days=today.daysTo(item.expiryDate);score+=100+(days<=3?30:0);break;}} const int row=m_table->rowCount();m_table->insertRow(row);m_table->setItem(row,0,new QTableWidgetItem(recipe.name));m_table->setItem(row,1,new QTableWidgetItem(needText.join(QStringLiteral("、"))));m_table->setItem(row,2,new QTableWidgetItem(QStringLiteral("%1/%2").arg(matched).arg(recipe.needs.size())));m_table->setItem(row,3,new QTableWidgetItem(QString::number(score)));m_table->setItem(row,4,new QTableWidgetItem(recipe.steps)); }
}

void RecipePage::cookSelected() {
    const int row=m_table->currentRow(); if(row<0){QMessageBox::warning(this,QStringLiteral("提示"),QStringLiteral("请先选择菜谱"));return;} const auto recipe=recipes().at(row); const auto inventory=DatabaseManager::listIngredients();
    for(const auto &need:recipe.needs){bool enough=false;for(const auto &item:inventory)if(item.name==need.name&&item.quantity>=need.quantity){enough=true;break;}if(!enough){QMessageBox::warning(this,QStringLiteral("库存不足"),QStringLiteral("缺少或库存不足：%1").arg(need.name));return;}}
    for(const auto &need:recipe.needs)for(const auto &item:inventory)if(item.name==need.name){QString error;if(!DatabaseManager::recordConsumption(item.id,need.quantity,QStringLiteral("正常消耗"),&error)){QMessageBox::warning(this,QStringLiteral("操作失败"),error);return;}break;}
    QMessageBox::information(this,QStringLiteral("烹饪成功"),QStringLiteral("已完成“%1”，库存已扣减。 ").arg(recipe.name)); refreshData();
}
