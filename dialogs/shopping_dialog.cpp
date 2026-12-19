#include "shopping_dialog.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QColor>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include "../database/database_manager.h"
#include "../ui/feedback.h"

ShoppingDialog::ShoppingDialog(QWidget *parent):QDialog(parent) {
    setObjectName(QStringLiteral("shoppingDialog"));setWindowTitle(QStringLiteral("采购清单"));resize(900,680);setMinimumSize(720,560);
    auto *root=new QVBoxLayout(this);
    root->setContentsMargins(20,18,20,16);root->setSpacing(12);

    auto *intro=new QFrame(this);intro->setObjectName(QStringLiteral("shoppingIntro"));
    auto *introLayout=new QVBoxLayout(intro);introLayout->setContentsMargins(16,12,16,12);introLayout->setSpacing(3);
    auto *title=new QLabel(QStringLiteral("采购清单"),intro);title->setObjectName("dialogTitle");introLayout->addWidget(title);
    auto *hint=new QLabel(QStringLiteral("整理需要购买的食材。标记已购不会改变库存，确认入库后才会增加库存。"),intro);
    hint->setObjectName(QStringLiteral("shoppingHint"));hint->setWordWrap(true);introLayout->addWidget(hint);root->addWidget(intro);

    auto *listCard=new QFrame(this);listCard->setObjectName(QStringLiteral("shoppingListCard"));
    auto *listLayout=new QVBoxLayout(listCard);listLayout->setContentsMargins(14,11,14,12);listLayout->setSpacing(8);
    auto *listHeader=new QHBoxLayout;auto *listTitle=new QLabel(QStringLiteral("待办食材"),listCard);listTitle->setObjectName(QStringLiteral("shoppingSectionTitle"));listHeader->addWidget(listTitle);listHeader->addStretch();m_summary=new QLabel(listCard);m_summary->setObjectName(QStringLiteral("shoppingSummary"));listHeader->addWidget(m_summary);listLayout->addLayout(listHeader);
    m_table=new QTableWidget(listCard);m_table->setObjectName(QStringLiteral("shoppingTable"));m_table->setColumnCount(5);m_table->setHorizontalHeaderLabels({QStringLiteral("食材"),QStringLiteral("数量"),QStringLiteral("单位"),QStringLiteral("来源"),QStringLiteral("状态")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);m_table->setSelectionMode(QAbstractItemView::SingleSelection);m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);m_table->setWordWrap(false);m_table->setShowGrid(false);m_table->setAlternatingRowColors(true);m_table->verticalHeader()->hide();m_table->verticalHeader()->setDefaultSectionSize(40);m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);m_table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);listLayout->addWidget(m_table);root->addWidget(listCard);

    auto *formCard=new QFrame(this);formCard->setObjectName(QStringLiteral("shoppingEditorCard"));
    auto *formLayout=new QVBoxLayout(formCard);formLayout->setContentsMargins(14,11,14,12);formLayout->setSpacing(9);
    auto *formTitle=new QLabel(QStringLiteral("添加或编辑条目"),formCard);formTitle->setObjectName(QStringLiteral("shoppingSectionTitle"));formLayout->addWidget(formTitle);
    auto *form=new QFormLayout;form->setContentsMargins(0,0,0,0);form->setHorizontalSpacing(12);form->setVerticalSpacing(8);form->setLabelAlignment(Qt::AlignRight|Qt::AlignVCenter);
    m_name=new QLineEdit(formCard);m_name->setObjectName(QStringLiteral("shoppingName"));m_name->setPlaceholderText(QStringLiteral("例如：鸡蛋、牛奶、青菜"));form->addRow(QStringLiteral("食材名称"),m_name);
    auto *amount=new QHBoxLayout;m_quantity=new QDoubleSpinBox(formCard);m_quantity->setDecimals(3);m_quantity->setRange(0.001,99999);m_quantity->setValue(1);
    m_quantity->setObjectName(QStringLiteral("shoppingQuantity"));m_unit=new QComboBox(formCard);m_unit->setObjectName(QStringLiteral("shoppingUnit"));m_unit->addItems({QStringLiteral("个"),QStringLiteral("克"),QStringLiteral("斤"),QStringLiteral("千克"),QStringLiteral("袋"),QStringLiteral("盒"),QStringLiteral("瓶")});m_unit->setEditable(true);amount->setSpacing(8);amount->addWidget(m_quantity,2);amount->addWidget(m_unit,1);form->addRow(QStringLiteral("采购数量"),amount);
    auto *stock=new QHBoxLayout;m_category=new QComboBox(formCard);m_category->setObjectName(QStringLiteral("shoppingCategory"));m_category->addItems({QStringLiteral("蔬菜"),QStringLiteral("水果"),QStringLiteral("肉蛋奶"),QStringLiteral("主食"),QStringLiteral("调味品"),QStringLiteral("其他")});m_category->setEditable(true);
    m_expiry=new QDateEdit(QDate::currentDate().addDays(7),formCard);m_expiry->setObjectName(QStringLiteral("shoppingExpiry"));m_expiry->setCalendarPopup(true);m_expiry->setMinimumDate(QDate::currentDate());m_expiry->setDisplayFormat("yyyy-MM-dd");stock->setSpacing(8);stock->addWidget(m_category,1);auto *expiryLabel=new QLabel(QStringLiteral("到期日期"),formCard);expiryLabel->setObjectName(QStringLiteral("shoppingInlineLabel"));stock->addWidget(expiryLabel);stock->addWidget(m_expiry,1);form->addRow(QStringLiteral("入库信息"),stock);formLayout->addLayout(form);root->addWidget(formCard);

    auto *actionRow=new QHBoxLayout;actionRow->setSpacing(8);auto *save=new QPushButton(QStringLiteral("保存条目"),this);save->setObjectName(QStringLiteral("shoppingSave"));auto *reset=new QPushButton(QStringLiteral("新增"),this);reset->setObjectName(QStringLiteral("shoppingReset"));auto *purchased=new QPushButton(QStringLiteral("切换已购"),this);purchased->setObjectName(QStringLiteral("shoppingPurchased"));auto *stockButton=new QPushButton(QStringLiteral("确认入库"),this);stockButton->setObjectName(QStringLiteral("shoppingStock"));auto *remove=new QPushButton(QStringLiteral("删除选中"),this);remove->setObjectName(QStringLiteral("shoppingRemove"));
    actionRow->addWidget(save);actionRow->addWidget(reset);actionRow->addStretch();actionRow->addWidget(purchased);actionRow->addWidget(stockButton);actionRow->addWidget(remove);root->addLayout(actionRow);
    auto *footer=new QHBoxLayout;m_status=new QLabel(this);m_status->setObjectName(QStringLiteral("shoppingStatus"));m_status->setWordWrap(true);footer->addWidget(m_status,1);auto *close=new QPushButton(QStringLiteral("关闭"),this);close->setObjectName(QStringLiteral("shoppingClose"));footer->addWidget(close,0,Qt::AlignRight);root->addLayout(footer);connect(close,&QPushButton::clicked,this,&QDialog::accept);
    connect(reset,&QPushButton::clicked,this,[this]{clearEditor();});
    connect(m_table,&QTableWidget::itemSelectionChanged,this,[this]{
        const int id=selectedId();if(id<0)return;
        QString error;const auto items=DatabaseManager::listShoppingItems(&error);if(!error.isEmpty()){m_status->setText(error);return;}
        for(const auto &i:items)if(i.id==id){m_editId=i.id;m_name->setText(i.name);m_quantity->setValue(i.quantity);m_unit->setCurrentText(i.unit);m_status->setText(i.stocked?QStringLiteral("该条目已入库，不能再次入库或修改；删除清单条目不会撤回库存。"):QStringLiteral("可编辑采购数量；入库前请核对分类与实际到期日期。"));break;}
    });
    connect(save,&QPushButton::clicked,this,[this]{
        ShoppingItem i;i.id=m_editId;i.name=m_name->text();i.quantity=m_quantity->value();i.unit=m_unit->currentText();i.source=QStringLiteral("手动添加");
        QString error;if(i.id>=0){const auto items=DatabaseManager::listShoppingItems(&error);if(!error.isEmpty()){m_status->setText(error);return;}for(const auto &old:items)if(old.id==i.id){i.purchased=old.purchased;i.source=old.source;break;}}
        if(!DatabaseManager::saveShoppingItem(i,&error)){m_status->setText(error);return;}refresh();clearEditor();m_status->setText(QStringLiteral("已保存采购条目"));
    });
    connect(purchased,&QPushButton::clicked,this,[this]{
        const int id=selectedId();if(id<0){m_status->setText(QStringLiteral("请先选择条目"));return;}
        QString error;const auto items=DatabaseManager::listShoppingItems(&error);if(!error.isEmpty()){m_status->setText(error);return;}
        for(auto i:items)if(i.id==id){i.purchased=!i.purchased;if(!DatabaseManager::saveShoppingItem(i,&error)){m_status->setText(error);return;}refresh();clearEditor();return;}
    });
    connect(stockButton,&QPushButton::clicked,this,[this]{
        const int id=selectedId();if(id<0){m_status->setText(QStringLiteral("请先保存并选择要入库的条目"));return;}
        const int row=m_table->currentRow();
        if(!Feedback::confirm(this,QStringLiteral("确认采购入库"),QStringLiteral("将清单中保存的 %1 %2 %3 加入库存，到期日期 %4。修改采购数量后请先保存。每条记录只能入库一次。").arg(m_table->item(row,0)->text(),m_table->item(row,1)->text(),m_table->item(row,2)->text(),m_expiry->date().toString(Qt::ISODate))))return;
        QString error;if(!DatabaseManager::stockShoppingItem(id,m_category->currentText(),m_expiry->date(),&error)){m_status->setText(error);return;}refresh();clearEditor();m_status->setText(QStringLiteral("已入库。可在食材管理中查看。"));
    });
    connect(remove,&QPushButton::clicked,this,[this]{const int id=selectedId();if(id<0)return;if(!Feedback::confirm(this,QStringLiteral("删除采购条目"),QStringLiteral("仅删除清单条目，不会删除已经购入的库存。")))return;QString error;if(!DatabaseManager::removeShoppingItem(id,&error)){m_status->setText(error);return;}refresh();clearEditor();});
    refresh();
}
int ShoppingDialog::selectedId() const {const int row=m_table->currentRow();return row>=0&&m_table->item(row,0)?m_table->item(row,0)->data(Qt::UserRole).toInt():-1;}
void ShoppingDialog::clearEditor(){m_editId=-1;m_table->clearSelection();m_table->setCurrentCell(-1,-1);m_name->clear();m_quantity->setValue(1);m_unit->setCurrentIndex(0);m_name->setFocus();}
void ShoppingDialog::refresh(){QString error;const auto items=DatabaseManager::listShoppingItems(&error);if(!error.isEmpty()){m_status->setText(error);return;}m_table->setRowCount(0);int pending=0;for(const auto &i:items){const int row=m_table->rowCount();m_table->insertRow(row);const QStringList values={i.name,QString::number(i.quantity,'g',12),i.unit,i.source,i.stocked?QStringLiteral("已入库"):(i.purchased?QStringLiteral("已购买"):QStringLiteral("待购买"))};for(int c=0;c<values.size();++c)m_table->setItem(row,c,new QTableWidgetItem(values[c]));m_table->item(row,0)->setData(Qt::UserRole,i.id);if(!i.purchased&&!i.stocked)++pending;}if(items.isEmpty()){m_table->setRowCount(1);auto *empty=new QTableWidgetItem(QStringLiteral("清单还是空的，填写下方表单添加食材"));empty->setTextAlignment(Qt::AlignCenter);empty->setForeground(QColor(QStringLiteral("#8B7460")));empty->setFlags(Qt::ItemIsEnabled);m_table->setItem(0,0,empty);m_table->setSpan(0,0,1,5);}m_summary->setText(QStringLiteral("共 %1 项 · %2 项待购买").arg(items.size()).arg(pending));const int visibleRows=qMax(1,m_table->rowCount());m_table->setFixedHeight(qBound(150,m_table->horizontalHeader()->height()+visibleRows*m_table->verticalHeader()->defaultSectionSize()+8,360));m_status->setText(QStringLiteral("选择清单条目可编辑；入库前请核对数量、分类和到期日期。"));}
