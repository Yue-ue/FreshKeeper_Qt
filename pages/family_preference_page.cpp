#include "family_preference_page.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTabWidget>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/feedback.h"

namespace {
QLabel *tagLabel(const QString &text, QWidget *parent) {
    auto *label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("background:#fffef9;color:#286650;border-radius:10px;padding:4px 9px;font-size:12px;"));
    return label;
}

void addPageHeader(QVBoxLayout *layout, const QString &titleText, const QString &hint,
                   QPushButton *backButton, QWidget *page) {
    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(titleText, page);
    title->setObjectName(QStringLiteral("familyTitle"));
    auto *subtitle = new QLabel(hint, page);
    subtitle->setObjectName(QStringLiteral("familySubtitle"));
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox);
    header->addStretch();
    if (backButton) {
        backButton->setObjectName(QStringLiteral("backButton"));
        header->addWidget(backButton);
    }
    layout->addLayout(header);
}
}

FamilyPreferencePage::FamilyPreferencePage(QWidget *parent) : BasePage(parent) {
    setStyleSheet(QStringLiteral(
        "QLabel#familyTitle{color:#704a3c;font-size:27px;font-weight:700;}"
        "QLabel#familySubtitle{color:#806d55;font-size:13px;}"
        "QFrame#personCard{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #fffef9,stop:0.55 #f8fffb,stop:1 #fff4f7);border:1px solid #ead9cb;border-radius:14px;}"
        "QFrame#personCard:hover{border:2px solid #c98661;}"
        "QLineEdit,QTextEdit{background:#fbfdfc;border:1px solid #d7e2dd;border-radius:8px;padding:8px 10px;color:#253b34;}"
        "QLineEdit:focus,QTextEdit:focus{border:2px solid #c98661;background:white;}"
        "QPushButton#addPerson,QPushButton#orderDesk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #86b964,stop:0.52 #66b8b2,stop:1 #de9faf);color:white;border:0;border-radius:9px;padding:9px 18px;font-weight:600;}"
        "QPushButton#addPerson:hover,QPushButton#orderDesk:hover{background:#6eaa85;}"
        "QPushButton#personEdit{background:#eaf5dd;color:#5d7d50;border:0;border-radius:7px;padding:6px 12px;}"
        "QPushButton#personDelete{background:#fff0ef;color:#b94a48;border:1px solid #f2c4c1;border-radius:7px;padding:6px 12px;}"
        "QPushButton#backButton{background:#fffef9;color:#8a5a44;border:1px solid #ead9cb;border-radius:9px;padding:8px 18px;}"
        "QPushButton#backButton:hover{background:#fff5e2;}"
        "QPushButton#save{background:#8a5a44;color:#ffffff;border:0;border-radius:9px;padding:10px 28px;font-weight:600;}"
        "QPushButton#discard{background:#fff5e2;color:#8a5a44;border:1px solid #ead9cb;border-radius:9px;padding:10px 24px;}"
        "QPushButton#orderPrimary{background:#8a5a44;color:white;border:0;border-radius:8px;padding:8px 18px;font-weight:600;}"
        "QPushButton#orderSoft{background:#f1f8eb;color:#5d7d50;border:1px solid #d8e5d2;border-radius:8px;padding:7px 14px;}"
        "QPushButton#orderDanger{background:#fff0ef;color:#b94a48;border:1px solid #f2c4c1;border-radius:8px;padding:7px 14px;}"
        "QTabWidget::pane{border:1px solid #ead9cb;border-radius:10px;background:#fffef9;}"
        "QTabBar::tab{padding:8px 18px;color:#806d55;} QTabBar::tab:selected{color:#704a3c;font-weight:700;border-bottom:2px solid #c98661;}"
        "QComboBox,QListWidget,QTableWidget{background:#fffef9;border:1px solid #d7e2dd;border-radius:8px;padding:7px;color:#43544e;}"));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(30, 26, 30, 26);
    m_innerStack = new QStackedWidget(this);
    outer->addWidget(m_innerStack, 1);

    auto *listPage = new QWidget(m_innerStack);
    auto *root = new QVBoxLayout(listPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);
    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("家人爱吃"), listPage);
    title->setObjectName(QStringLiteral("familyTitle"));
    auto *subtitle = new QLabel(QStringLiteral("记录家人的喜好与禁忌，让每日推荐和点菜更懂每个人"), listPage);
    subtitle->setObjectName(QStringLiteral("familySubtitle"));
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    header->addLayout(titleBox);
    header->addStretch();
    auto *orderButton = new QPushButton(QStringLiteral("点菜台"), listPage);
    orderButton->setObjectName(QStringLiteral("orderDesk"));
    auto *addButton = new QPushButton(QStringLiteral("＋ 添加家人"), listPage);
    addButton->setObjectName(QStringLiteral("addPerson"));
    header->addWidget(orderButton);
    header->addWidget(addButton);
    root->addLayout(header);

    auto *summary = new QHBoxLayout;
    m_countLabel = new QLabel(listPage);
    m_countLabel->setStyleSheet(QStringLiteral("color:#527067;font-size:13px;"));
    summary->addWidget(m_countLabel);
    summary->addStretch();
    root->addLayout(summary);

    auto *scroll = new QScrollArea(listPage);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *container = new QWidget;
    container->setStyleSheet(QStringLiteral("background:transparent;"));
    m_cardsLayout = new QGridLayout(container);
    m_cardsLayout->setContentsMargins(2, 4, 10, 10);
    m_cardsLayout->setHorizontalSpacing(16);
    m_cardsLayout->setVerticalSpacing(16);
    scroll->setWidget(container);
    root->addWidget(scroll, 1);
    m_innerStack->addWidget(listPage);

    connect(addButton, &QPushButton::clicked, this, [this] { showPersonDialog(); });
    connect(orderButton, &QPushButton::clicked, this, &FamilyPreferencePage::openOrderDialog);
    refreshData();
}

QWidget *FamilyPreferencePage::createPersonCard(const FamilyPreference &item) {
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("personCard"));
    card->setMinimumHeight(230);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 15, 16, 14);
    layout->setSpacing(8);
    auto *top = new QHBoxLayout;
    auto *avatar = new QLabel(QStringLiteral("♡"), card);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setFixedSize(42, 42);
    avatar->setStyleSheet(QStringLiteral("background:#fffef9;color:#8a5a44;border-radius:21px;font-size:24px;font-weight:700;"));
    top->addWidget(avatar);
    auto *name = new QLabel(item.memberName, card);
    name->setStyleSheet(QStringLiteral("color:#704a3c;font-size:19px;font-weight:700;"));
    top->addWidget(name);
    top->addStretch();
    layout->addLayout(top);
    auto *like = new QLabel(QStringLiteral("喜欢：%1").arg(item.favoriteDishes.isEmpty() ? QStringLiteral("暂未填写") : item.favoriteDishes), card);
    like->setWordWrap(true); like->setStyleSheet(QStringLiteral("color:#36564b;font-size:13px;")); layout->addWidget(like);
    auto *taste = new QLabel(QStringLiteral("口味：%1").arg(item.taste.isEmpty() ? QStringLiteral("暂未填写") : item.taste), card);
    taste->setWordWrap(true); taste->setStyleSheet(QStringLiteral("color:#36564b;font-size:13px;")); layout->addWidget(taste);
    auto *tags = new QHBoxLayout;
    tags->addWidget(tagLabel(QStringLiteral("忌口：%1").arg(item.dislikes.isEmpty() ? QStringLiteral("无") : item.dislikes), card));
    tags->addWidget(tagLabel(QStringLiteral("过敏：%1").arg(item.allergies.isEmpty() ? QStringLiteral("无") : item.allergies), card)); tags->addStretch(); layout->addLayout(tags);
    auto *note = new QLabel(QStringLiteral("备注：%1").arg(item.notes.isEmpty() ? QStringLiteral("无") : item.notes), card);
    note->setWordWrap(true); note->setStyleSheet(QStringLiteral("color:#8b7467;font-size:12px;")); layout->addWidget(note);
    auto *buttons = new QHBoxLayout; auto *edit = new QPushButton(QStringLiteral("编辑"), card); edit->setObjectName(QStringLiteral("personEdit")); auto *remove = new QPushButton(QStringLiteral("删除"), card); remove->setObjectName(QStringLiteral("personDelete")); buttons->addWidget(edit); buttons->addWidget(remove); buttons->addStretch(); layout->addLayout(buttons);
    connect(edit, &QPushButton::clicked, this, [this, item] { showPersonDialog(item.id); }); connect(remove, &QPushButton::clicked, this, [this, item] { removePerson(item.id); });
    return card;
}

void FamilyPreferencePage::refreshData() {
    if (!m_cardsLayout) return;
    while (QLayoutItem *child = m_cardsLayout->takeAt(0)) { if (child->widget()) child->widget()->deleteLater(); delete child; }
    const auto items = DatabaseManager::listFamilyPreferences(); m_countLabel->setText(QStringLiteral("已记录 %1 位家人 · 点击卡片下方按钮可以编辑偏好").arg(items.size()));
    int index = 0; for (const auto &item : items) { m_cardsLayout->addWidget(createPersonCard(item), index / 2, index % 2); ++index; }
    if (index == 0) { auto *empty = new QLabel(QStringLiteral("还没有添加家人\n点击右上角“＋ 添加家人”开始记录")); empty->setAlignment(Qt::AlignCenter); empty->setStyleSheet(QStringLiteral("color:#8b7467;font-size:15px;padding:80px;")); m_cardsLayout->addWidget(empty, 0, 0, 1, 2); }
    m_cardsLayout->setColumnStretch(0, 1); m_cardsLayout->setColumnStretch(1, 1);
}

void FamilyPreferencePage::showListPage() {
    refreshData(); m_innerStack->setCurrentIndex(0);
    while (m_innerStack->count() > 1) { QWidget *page = m_innerStack->widget(1); m_innerStack->removeWidget(page); page->deleteLater(); }
}

void FamilyPreferencePage::showPersonDialog(int id) {
    FamilyPreference editing; editing.id = id;
    if (id >= 0) for (const auto &item : DatabaseManager::listFamilyPreferences()) if (item.id == id) { editing = item; break; }
    auto *page = new QWidget(m_innerStack); auto *layout = new QVBoxLayout(page); layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(10);
    auto *back = new QPushButton(QStringLiteral("← 返回家人爱吃"), page); addPageHeader(layout, id < 0 ? QStringLiteral("添加家人") : QStringLiteral("编辑家人资料"), QStringLiteral("把家人的口味记下来，之后的推荐和点菜会更贴心。"), back, page);
    auto *form = new QFormLayout; form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter); form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); form->setHorizontalSpacing(18); form->setVerticalSpacing(10);
    auto *name = new QLineEdit(page); name->setPlaceholderText(QStringLiteral("例如：妈妈、爸爸、小明")); name->setText(editing.memberName); auto *taste = new QLineEdit(page); taste->setPlaceholderText(QStringLiteral("例如：清淡、微辣、少油少盐")); taste->setText(editing.taste);
    auto *like = new QTextEdit(page); like->setPlaceholderText(QStringLiteral("喜欢的菜或食材，例如：西红柿炒鸡蛋、饺子")); like->setPlainText(editing.favoriteDishes); like->setFixedHeight(80); auto *hate = new QTextEdit(page); hate->setPlaceholderText(QStringLiteral("不喜欢或忌口，例如：香菜、肥肉")); hate->setPlainText(editing.dislikes); hate->setFixedHeight(80); auto *allergy = new QTextEdit(page); allergy->setPlaceholderText(QStringLiteral("过敏信息，例如：虾、花生；没有请填写无")); allergy->setPlainText(editing.allergies); allergy->setFixedHeight(80); auto *notes = new QTextEdit(page); notes->setPlaceholderText(QStringLiteral("其他备注，例如：晚餐不吃辣")); notes->setPlainText(editing.notes); notes->setFixedHeight(80);
    form->addRow(QStringLiteral("家人名字"), name); form->addRow(QStringLiteral("口味偏好"), taste); form->addRow(QStringLiteral("喜欢 like"), like); form->addRow(QStringLiteral("不喜欢 hate"), hate); form->addRow(QStringLiteral("过敏"), allergy); form->addRow(QStringLiteral("备注"), notes); layout->addLayout(form); layout->addStretch();
    auto *buttons = new QHBoxLayout; buttons->addStretch(); auto *discard = new QPushButton(QStringLiteral("丢弃修改"), page); discard->setObjectName(QStringLiteral("discard")); auto *save = new QPushButton(QStringLiteral("保存资料"), page); save->setObjectName(QStringLiteral("save")); buttons->addWidget(discard); buttons->addWidget(save); layout->addLayout(buttons);
    m_innerStack->addWidget(page); m_innerStack->setCurrentWidget(page);
    connect(back, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage); connect(discard, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage);
    connect(save, &QPushButton::clicked, this, [this, id, name, taste, like, hate, allergy, notes] { if (name->text().trimmed().isEmpty()) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请输入家人名字"), Feedback::Kind::Warning); name->setFocus(); return; } FamilyPreference item; item.id = id; item.memberName = name->text().trimmed(); item.taste = taste->text().trimmed(); item.favoriteDishes = like->toPlainText().trimmed(); item.dislikes = hate->toPlainText().trimmed(); item.allergies = allergy->toPlainText().trimmed(); item.notes = notes->toPlainText().trimmed(); QString error; if (!DatabaseManager::saveFamilyPreference(item, &error)) { Feedback::show(this, QStringLiteral("保存失败"), error, Feedback::Kind::Warning); return; } showListPage(); });
}

void FamilyPreferencePage::removePerson(int id) { if (!Feedback::confirm(this, QStringLiteral("确认删除"), QStringLiteral("确定删除这位家人的资料吗？"))) return; QString error; if (!DatabaseManager::removeFamilyPreference(id, &error)) Feedback::show(this, QStringLiteral("删除失败"), error, Feedback::Kind::Warning); else refreshData(); }

void FamilyPreferencePage::openOrderDialog() {
    auto *page = new QWidget(m_innerStack); auto *layout = new QVBoxLayout(page); layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(10); auto *back = new QPushButton(QStringLiteral("← 返回家人爱吃"), page); addPageHeader(layout, QStringLiteral("家庭点菜台"), QStringLiteral("家人点菜，做饭的人统一查看和安排。"), back, page); auto *tabs = new QTabWidget(page); layout->addWidget(tabs, 1);
    auto *orderPage = new QWidget(tabs); auto *orderLayout = new QVBoxLayout(orderPage); orderLayout->setContentsMargins(18, 18, 18, 18); orderLayout->setSpacing(12); auto *member = new QComboBox(orderPage); for (const auto &item : DatabaseManager::listFamilyPreferences()) member->addItem(item.memberName); member->setPlaceholderText(QStringLiteral("先添加家人后即可点菜")); orderLayout->addWidget(new QLabel(QStringLiteral("谁想点菜"), orderPage)); orderLayout->addWidget(member); auto *menu = new QListWidget(orderPage); for (const auto &dish : DatabaseManager::listMenuDishes()) menu->addItem(dish); menu->setSelectionMode(QAbstractItemView::SingleSelection); orderLayout->addWidget(new QLabel(QStringLiteral("今日菜单"), orderPage)); orderLayout->addWidget(menu, 1); auto *order = new QPushButton(QStringLiteral("提交点菜"), orderPage); order->setObjectName(QStringLiteral("orderPrimary")); order->setEnabled(member->count() > 0 && menu->count() > 0); orderLayout->addWidget(order); tabs->addTab(orderPage, QStringLiteral("我要点菜"));
    auto *boardPage = new QWidget(tabs); auto *boardLayout = new QVBoxLayout(boardPage); boardLayout->setContentsMargins(18, 18, 18, 18); boardLayout->setSpacing(10); auto *orderTable = new QTableWidget(boardPage); orderTable->setColumnCount(5); orderTable->setHorizontalHeaderLabels({QStringLiteral("家人"), QStringLiteral("菜品"), QStringLiteral("状态"), QStringLiteral("点菜时间"), QStringLiteral("编号")}); orderTable->setSelectionBehavior(QAbstractItemView::SelectRows); orderTable->setSelectionMode(QAbstractItemView::SingleSelection); orderTable->setEditTriggers(QAbstractItemView::NoEditTriggers); orderTable->setAlternatingRowColors(true); orderTable->setShowGrid(false); orderTable->verticalHeader()->setVisible(false); orderTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); orderTable->setColumnHidden(4, true); boardLayout->addWidget(orderTable, 1); auto *boardButtons = new QHBoxLayout; auto *start = new QPushButton(QStringLiteral("开始制作"), boardPage); start->setObjectName(QStringLiteral("orderSoft")); auto *done = new QPushButton(QStringLiteral("标记完成"), boardPage); done->setObjectName(QStringLiteral("orderPrimary")); boardButtons->addWidget(start); boardButtons->addWidget(done); boardButtons->addStretch(); boardLayout->addLayout(boardButtons); tabs->addTab(boardPage, QStringLiteral("订单看板"));
    auto *menuPage = new QWidget(tabs); auto *menuLayout = new QVBoxLayout(menuPage); menuLayout->setContentsMargins(18, 18, 18, 18); menuLayout->setSpacing(10); auto *menuHint = new QLabel(QStringLiteral("做饭的人可以维护今天可点的菜。保存后会同步到家人的点菜页。"), menuPage); menuHint->setWordWrap(true); menuHint->setStyleSheet(QStringLiteral("color:#806d55;font-size:12px;")); menuLayout->addWidget(menuHint); auto *menuEditor = new QListWidget(menuPage); for (const auto &dish : DatabaseManager::listMenuDishes()) menuEditor->addItem(dish); menuLayout->addWidget(menuEditor, 1); auto *newDish = new QLineEdit(menuPage); newDish->setPlaceholderText(QStringLiteral("输入菜名，例如：清蒸鲈鱼")); auto *addDish = new QPushButton(QStringLiteral("加入菜单"), menuPage); addDish->setObjectName(QStringLiteral("orderSoft")); auto *removeDish = new QPushButton(QStringLiteral("移除选中"), menuPage); removeDish->setObjectName(QStringLiteral("orderDanger")); auto *menuButtons = new QHBoxLayout; menuButtons->addWidget(newDish, 1); menuButtons->addWidget(addDish); menuButtons->addWidget(removeDish); menuLayout->addLayout(menuButtons); auto *saveMenu = new QPushButton(QStringLiteral("保存今日菜单"), menuPage); saveMenu->setObjectName(QStringLiteral("orderPrimary")); menuLayout->addWidget(saveMenu); tabs->addTab(menuPage, QStringLiteral("管理菜单"));
    auto refreshBoard = [orderTable] { orderTable->setRowCount(0); for (const auto &item : DatabaseManager::listFamilyOrders()) { const int row = orderTable->rowCount(); orderTable->insertRow(row); const QList<QString> values = {item.memberName, item.dishName, item.status, item.orderedAt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm")), QString::number(item.id)}; for (int col = 0; col < values.size(); ++col) orderTable->setItem(row, col, new QTableWidgetItem(values.at(col))); if (item.status == QStringLiteral("已完成")) orderTable->item(row, 2)->setForeground(QColor("#3d8b70")); else if (item.status == QStringLiteral("制作中")) orderTable->item(row, 2)->setForeground(QColor("#4a87c7")); } if (orderTable->rowCount() == 0) { orderTable->setRowCount(1); auto *empty = new QTableWidgetItem(QStringLiteral("还没有点菜订单")); empty->setTextAlignment(Qt::AlignCenter); empty->setForeground(QColor("#8b7467")); orderTable->setItem(0, 0, empty); orderTable->setSpan(0, 0, 1, 5); } };
    refreshBoard(); m_innerStack->addWidget(page); m_innerStack->setCurrentWidget(page); connect(back, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage);
    connect(order, &QPushButton::clicked, this, [this, member, menu, tabs, refreshBoard] { if (member->currentIndex() < 0 || !menu->currentItem()) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请先添加家人并选择菜品"), Feedback::Kind::Warning); return; } QString error; if (!DatabaseManager::addFamilyOrder(member->currentText(), menu->currentItem()->text(), &error)) { Feedback::show(this, QStringLiteral("点菜失败"), error, Feedback::Kind::Warning); return; } refreshBoard(); tabs->setCurrentIndex(1); Feedback::show(this, QStringLiteral("点菜成功"), QStringLiteral("订单已提交，现在可以在订单看板查看进度。"), Feedback::Kind::Success); });
    auto updateOrder = [this, orderTable, refreshBoard](const QString &status) { const int row = orderTable->currentRow(); if (row < 0 || !orderTable->item(row, 4)) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请选择一条订单"), Feedback::Kind::Warning); return; } QString error; if (!DatabaseManager::updateFamilyOrderStatus(orderTable->item(row, 4)->text().toInt(), status, &error)) { Feedback::show(this, QStringLiteral("更新失败"), error, Feedback::Kind::Warning); return; } refreshBoard(); };
    connect(start, &QPushButton::clicked, this, [updateOrder] { updateOrder(QStringLiteral("制作中")); }); connect(done, &QPushButton::clicked, this, [updateOrder] { updateOrder(QStringLiteral("已完成")); }); connect(addDish, &QPushButton::clicked, this, [this, newDish, menuEditor] { const QString dish = newDish->text().trimmed(); if (dish.isEmpty()) return; for (int i = 0; i < menuEditor->count(); ++i) if (menuEditor->item(i)->text() == dish) { Feedback::show(this, QStringLiteral("菜单提示"), QStringLiteral("菜单中已有这道菜"), Feedback::Kind::Warning); return; } menuEditor->addItem(dish); newDish->clear(); }); connect(removeDish, &QPushButton::clicked, this, [menuEditor] { delete menuEditor->takeItem(menuEditor->currentRow()); }); connect(saveMenu, &QPushButton::clicked, this, [this, menuEditor, menu, order] { QStringList dishes; for (int i = 0; i < menuEditor->count(); ++i) dishes << menuEditor->item(i)->text(); if (dishes.isEmpty()) { Feedback::show(this, QStringLiteral("菜单提示"), QStringLiteral("今日菜单至少保留一道菜"), Feedback::Kind::Warning); return; } QString error; if (!DatabaseManager::saveMenuDishes(dishes, &error)) { Feedback::show(this, QStringLiteral("保存失败"), error, Feedback::Kind::Warning); return; } menu->clear(); menu->addItems(dishes); order->setEnabled(menu->count() > 0); Feedback::show(this, QStringLiteral("已保存"), QStringLiteral("今日菜单已更新。"), Feedback::Kind::Success); });
}
