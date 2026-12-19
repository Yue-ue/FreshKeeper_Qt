#include "family_preference_page.h"

#include "../ui/backdrop.h"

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
#include <QRegularExpression>
#include <QScrollArea>
#include <QSize>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTabWidget>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/ornament.h"
#include "../ui/dish_icons.h"
#include "../ui/feedback.h"
#include "../ui/family_food_safety.h"

namespace {
QListWidgetItem *makeDishItem(const QString &dish) {
    auto *item = new QListWidgetItem(DishIcons::iconFor(dish, 40), dish);
    item->setSizeHint(QSize(0, 52));
    return item;
}

void fillDishList(QListWidget *list, const QStringList &dishes) {
    list->clear();
    for (const auto &dish : dishes) list->addItem(makeDishItem(dish));
}

QString allergyConflict(const QString &dish) {
    struct KnownDish { QString name; QString description; QString steps; QStringList ingredients; };
    const QList<KnownDish> knownDishes = {
        {QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("酸甜开胃的家常快手菜"), QStringLiteral("西红柿 鸡蛋"), {QStringLiteral("西红柿"),QStringLiteral("鸡蛋")} },
        {QStringLiteral("土豆牛肉"), QStringLiteral("软糯入味，适合午餐"), QStringLiteral("牛肉 土豆 葱 姜 生抽"), {QStringLiteral("牛肉"),QStringLiteral("土豆")} },
        {QStringLiteral("蔬菜沙拉"), QStringLiteral("清爽健康的低负担搭配"), QStringLiteral("生菜 黄瓜 番茄"), {QStringLiteral("生菜"),QStringLiteral("黄瓜"),QStringLiteral("番茄")} },
        {QStringLiteral("青椒肉丝"), QStringLiteral("下饭家常菜"), QStringLiteral("青椒 猪肉 生抽 淀粉"), {QStringLiteral("青椒"),QStringLiteral("猪肉")} },
        {QStringLiteral("番茄鸡蛋面"), QStringLiteral("快手主食"), QStringLiteral("番茄 鸡蛋 面条"), {QStringLiteral("番茄"),QStringLiteral("鸡蛋"),QStringLiteral("面条")} },
        {QStringLiteral("鸡蛋羹"), QStringLiteral("软嫩细腻"), QStringLiteral("鸡蛋 生抽 香油"), {QStringLiteral("鸡蛋")} }
    };
    for (const auto &known : knownDishes) {
        if (known.name.compare(dish, Qt::CaseInsensitive) == 0) {
            return FamilyFoodSafety::conflictForHousehold(DatabaseManager::listFamilyPreferences(), known.name, known.description, known.steps, known.ingredients, false);
        }
    }
    for (const auto &member : DatabaseManager::listFamilyPreferences()) {
        const QString conflict = FamilyFoodSafety::conflictForMember(member, dish, {}, {}, {}, false);
        if (!conflict.isEmpty()) return conflict + QStringLiteral("；请核实整道菜的配料后再继续。");
    }
    for (const auto &member : DatabaseManager::listFamilyPreferences()) {
        if (!FamilyFoodSafety::preferenceTerms(member.allergies).isEmpty())
            return QStringLiteral("这道自定义菜尚未录入完整配料，无法核实家庭过敏风险。请先选用配料明确的预置菜谱。");
    }
    return {};
}

void addPageHeader(QVBoxLayout *layout, const QString &titleText, const QString &hint,
                   QPushButton *backButton, QWidget *page) {
    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(titleText, page);
    title->setObjectName(QStringLiteral("familyTitle"));
    auto *subtitle = new ChipLabel(hint, page);
    subtitle->setObjectName(QStringLiteral("noteChip"));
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
    setObjectName(QStringLiteral("familyPreferencePage"));
    auto *outer = new QVBoxLayout(this);
    // 落在底图中央羊皮纸面板内沿（与其他页一致）
    const QRect inner = Backdrop::winRect(Backdrop::panelInner());
    outer->setContentsMargins(inner.left(), inner.top(),
                              Backdrop::WIN_W - inner.right(),
                              Backdrop::WIN_H - inner.bottom());
    m_innerStack = new QStackedWidget(this);
    outer->addWidget(m_innerStack, 1);

    auto *listPage = new QWidget(m_innerStack);
    auto *root = new QVBoxLayout(listPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(7);
    auto *header = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("家人爱吃"), listPage); title->hide();
    title->setObjectName(QStringLiteral("familyTitle"));
    auto *subtitle = new ChipLabel(QStringLiteral("记录家人口味与忌口"), listPage);
    subtitle->setObjectName(QStringLiteral("noteChip"));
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
    summary->setContentsMargins(0, 0, 0, 0);
    m_countLabel = new LedgerBand(QString(), listPage);
    m_countLabel->setObjectName(QStringLiteral("familyCountBand"));
    summary->addWidget(m_countLabel);
    auto *summaryHint = new QLabel(QStringLiteral("偏好将用于菜谱推荐与家庭点菜"), listPage);
    summaryHint->setObjectName(QStringLiteral("familySummaryHint"));
    summary->addWidget(summaryHint);
    summary->addStretch();
    root->addLayout(summary);

    auto *scroll = new QScrollArea(listPage);
    scroll->setObjectName(QStringLiteral("pageScroll"));  // 复用全局透明背景规则
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *container = new QWidget;
    container->setObjectName(QStringLiteral("familyCardsContainer"));
    m_cardsLayout = new QGridLayout(container);
    m_cardsLayout->setContentsMargins(0, 2, 0, 2);
    m_cardsLayout->setHorizontalSpacing(0);
    m_cardsLayout->setVerticalSpacing(12);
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
    card->setAttribute(Qt::WA_StyledBackground, true);
    card->setMinimumHeight(205);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(20);

    auto *identity = new QHBoxLayout;
    identity->setSpacing(12);
    auto *avatar = new QLabel(QStringLiteral("♡"), card);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setFixedSize(58, 58);
    avatar->setObjectName(QStringLiteral("personAvatar"));
    identity->addWidget(avatar);
    auto *name = new QLabel(item.memberName, card);
    name->setObjectName(QStringLiteral("personName"));
    name->setWordWrap(true);
    name->setMinimumWidth(74);
    identity->addWidget(name);
    auto *identityWidget = new QWidget(card);
    identityWidget->setLayout(identity);
    identityWidget->setFixedWidth(176);
    layout->addWidget(identityWidget, 0, Qt::AlignVCenter);

    auto *divider = new QFrame(card);
    divider->setObjectName(QStringLiteral("personDivider"));
    divider->setFrameShape(QFrame::VLine);
    divider->setFrameShadow(QFrame::Plain);
    layout->addWidget(divider);

    auto *details = new QVBoxLayout;
    details->setContentsMargins(0, 0, 0, 0);
    details->setSpacing(8);
    auto *fields = new QGridLayout;
    fields->setContentsMargins(0, 0, 0, 0);
    fields->setHorizontalSpacing(10);
    fields->setVerticalSpacing(7);
    const auto addField = [card, fields](int row, int column, const QString &labelText, const QString &valueText, int columnSpan) {
        auto *field = new QWidget(card);
        field->setObjectName(QStringLiteral("personField"));
        field->setMinimumHeight(40);
        auto *fieldLayout = new QHBoxLayout(field);
        fieldLayout->setContentsMargins(9, 4, 9, 4);
        fieldLayout->setSpacing(7);
        auto *label = new QLabel(labelText, field);
        label->setObjectName(QStringLiteral("personFieldLabel"));
        label->setMinimumWidth(42);
        auto *value = new QLabel(valueText, field);
        value->setObjectName(QStringLiteral("personFieldValue"));
        value->setWordWrap(true);
        fieldLayout->addWidget(label);
        fieldLayout->addWidget(value, 1);
        fields->addWidget(field, row, column, 1, columnSpan);
    };
    addField(0, 0, QStringLiteral("喜欢"), item.favoriteDishes.isEmpty() ? QStringLiteral("暂未填写") : item.favoriteDishes, 1);
    addField(0, 1, QStringLiteral("口味"), item.taste.isEmpty() ? QStringLiteral("暂未填写") : item.taste, 1);
    addField(1, 0, QStringLiteral("忌口"), item.dislikes.isEmpty() ? QStringLiteral("无") : item.dislikes, 1);
    addField(1, 1, QStringLiteral("过敏"), item.allergies.isEmpty() ? QStringLiteral("无") : item.allergies, 1);
    addField(2, 0, QStringLiteral("备注"), item.notes.isEmpty() ? QStringLiteral("无") : item.notes, 2);
    fields->setColumnStretch(0, 1);
    fields->setColumnStretch(1, 1);
    details->addLayout(fields, 1);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(9);
    buttons->addStretch();
    auto *edit = new QPushButton(QStringLiteral("编辑偏好"), card);
    edit->setObjectName(QStringLiteral("personEdit"));
    auto *remove = new QPushButton(QStringLiteral("删除"), card);
    remove->setObjectName(QStringLiteral("personDelete"));
    buttons->addWidget(edit);
    buttons->addWidget(remove);
    details->addLayout(buttons);
    layout->addLayout(details, 1);
    connect(edit, &QPushButton::clicked, this, [this, item] { showPersonDialog(item.id); }); connect(remove, &QPushButton::clicked, this, [this, item] { removePerson(item.id); });
    return card;
}

void FamilyPreferencePage::refreshData() {
    if (!m_cardsLayout) return;
    while (QLayoutItem *child = m_cardsLayout->takeAt(0)) { if (child->widget()) child->widget()->deleteLater(); delete child; }
    const auto items = DatabaseManager::listFamilyPreferences(); m_countLabel->setBandText(QStringLiteral("已记录 %1 位家人 · 点击编辑偏好").arg(items.size()));
    m_cardsLayout->setRowStretch(0, 0);
    const Qt::Alignment cardAlignment = items.size() == 1 ? Qt::Alignment(Qt::AlignVCenter) : Qt::Alignment();
    int index = 0; for (const auto &item : items) { m_cardsLayout->addWidget(createPersonCard(item), index, 0, 1, 1, cardAlignment); ++index; }
    if (index == 0) { auto *emptyCard = new QFrame; emptyCard->setObjectName(QStringLiteral("familyEmptyCard")); auto *emptyLayout = new QVBoxLayout(emptyCard); emptyLayout->setContentsMargins(20, 18, 20, 18); emptyLayout->setSpacing(5); auto *emptyTitle = new QLabel(QStringLiteral("还没有添加家人"), emptyCard); emptyTitle->setObjectName(QStringLiteral("familyEmptyTitle")); emptyTitle->setAlignment(Qt::AlignCenter); auto *emptyHint = new QLabel(QStringLiteral("点击右上角“＋ 添加家人”记录口味、忌口和过敏信息"), emptyCard); emptyHint->setObjectName(QStringLiteral("familyEmptyHint")); emptyHint->setAlignment(Qt::AlignCenter); emptyHint->setWordWrap(true); emptyLayout->addWidget(emptyTitle); emptyLayout->addWidget(emptyHint); m_cardsLayout->addWidget(emptyCard, 0, 0); }
    m_cardsLayout->setColumnStretch(0, 1);
    if (items.size() == 1) m_cardsLayout->setRowStretch(0, 1);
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
    form->addRow(QStringLiteral("家人名字"), name); form->addRow(QStringLiteral("口味偏好"), taste); form->addRow(QStringLiteral("喜欢的菜"), like); form->addRow(QStringLiteral("不喜欢或忌口"), hate); form->addRow(QStringLiteral("过敏"), allergy); form->addRow(QStringLiteral("备注"), notes); layout->addLayout(form); layout->addStretch();
    auto *buttons = new QHBoxLayout; buttons->addStretch(); auto *discard = new QPushButton(QStringLiteral("丢弃修改"), page); discard->setObjectName(QStringLiteral("discard")); auto *save = new QPushButton(QStringLiteral("保存资料"), page); save->setObjectName(QStringLiteral("save")); buttons->addWidget(discard); buttons->addWidget(save); layout->addLayout(buttons);
    m_innerStack->addWidget(page); m_innerStack->setCurrentWidget(page);
    connect(back, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage); connect(discard, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage);
    connect(save, &QPushButton::clicked, this, [this, id, name, taste, like, hate, allergy, notes] { if (name->text().trimmed().isEmpty()) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请输入家人名字"), Feedback::Kind::Warning); name->setFocus(); return; } FamilyPreference item; item.id = id; item.memberName = name->text().trimmed(); item.taste = taste->text().trimmed(); item.favoriteDishes = like->toPlainText().trimmed(); item.dislikes = hate->toPlainText().trimmed(); item.allergies = allergy->toPlainText().trimmed(); item.notes = notes->toPlainText().trimmed(); QString error; if (!DatabaseManager::saveFamilyPreference(item, &error)) { Feedback::show(this, QStringLiteral("保存失败"), error, Feedback::Kind::Warning); return; } showListPage(); });
}

void FamilyPreferencePage::removePerson(int id) { if (!Feedback::confirm(this, QStringLiteral("确认删除"), QStringLiteral("确定删除这位家人的资料吗？"))) return; QString error; if (!DatabaseManager::removeFamilyPreference(id, &error)) Feedback::show(this, QStringLiteral("删除失败"), error, Feedback::Kind::Warning); else refreshData(); }

void FamilyPreferencePage::openOrderDialog() {
    auto *page = new QWidget(m_innerStack);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    auto *back = new QPushButton(QStringLiteral("← 返回家人爱吃"), page);
    addPageHeader(layout, QStringLiteral("家庭点菜台"), QStringLiteral("家人点菜，做饭的人统一查看和安排。"), back, page);
    auto *tabs = new QTabWidget(page);
    tabs->setObjectName(QStringLiteral("familyOrderTabs"));
    layout->addWidget(tabs, 1);

    /* ---------- 我要点菜 ---------- */
    auto *orderPage = new QWidget(tabs);
    auto *orderLayout = new QVBoxLayout(orderPage);
    orderLayout->setContentsMargins(18, 18, 18, 18);
    orderLayout->setSpacing(10);
    auto *memberLabel = new QLabel(QStringLiteral("谁想点菜"), orderPage);
    memberLabel->setObjectName(QStringLiteral("sectionTitle"));
    orderLayout->addWidget(memberLabel);
    auto *member = new QComboBox(orderPage);
    for (const auto &item : DatabaseManager::listFamilyPreferences()) member->addItem(item.memberName);
    member->setPlaceholderText(QStringLiteral("先添加家人后即可点菜"));
    orderLayout->addWidget(member);

    auto *menuLabel = new QLabel(QStringLiteral("今日菜单"), orderPage);
    menuLabel->setObjectName(QStringLiteral("sectionTitle"));
    orderLayout->addWidget(menuLabel);
    auto *menu = new QListWidget(orderPage);
    menu->setObjectName(QStringLiteral("dishList"));
    menu->setIconSize(QSize(40, 40));
    menu->setSpacing(2);
    menu->setSelectionMode(QAbstractItemView::SingleSelection);
    fillDishList(menu, DatabaseManager::listMenuDishes());
    orderLayout->addWidget(menu, 1);
    auto *menuEmpty = new QLabel(QStringLiteral("今日菜单还是空的 · 去「管理菜单」加几道菜"), orderPage);
    menuEmpty->setObjectName(QStringLiteral("orderHint"));
    menuEmpty->setAlignment(Qt::AlignCenter);
    orderLayout->addWidget(menuEmpty);

    auto *submitRow = new QHBoxLayout;
    auto *submitHint = new QLabel(QStringLiteral("选好一道菜再提交，做饭的人会在订单看板看到"), orderPage);
    submitHint->setObjectName(QStringLiteral("orderHint"));
    auto *order = new QPushButton(QStringLiteral("提交点菜"), orderPage);
    order->setObjectName(QStringLiteral("orderPrimary"));
    order->setCursor(Qt::PointingHandCursor);
    order->setMinimumHeight(38);
    submitRow->addWidget(submitHint);
    submitRow->addStretch();
    submitRow->addWidget(order);
    orderLayout->addLayout(submitRow);
    tabs->addTab(orderPage, QStringLiteral("我要点菜"));

    auto syncMenuState = [menu, menuEmpty, order, member] {
        menuEmpty->setVisible(menu->count() == 0);
        order->setEnabled(member->count() > 0 && menu->count() > 0);
    };
    syncMenuState();

    /* ---------- 订单看板 ---------- */
    auto *boardPage = new QWidget(tabs);
    auto *boardLayout = new QVBoxLayout(boardPage);
    boardLayout->setContentsMargins(18, 18, 18, 18);
    boardLayout->setSpacing(12);
    auto *boardSummary = new QHBoxLayout;
    boardSummary->setSpacing(8);
    auto *boardTitle = new QLabel(QStringLiteral("订单列表"), boardPage);
    boardTitle->setObjectName(QStringLiteral("orderBoardTitle"));
    boardSummary->addWidget(boardTitle);
    auto *orderCount = new QLabel(QStringLiteral("共 0 单"), boardPage);
    orderCount->setObjectName(QStringLiteral("orderBoardCount"));
    boardSummary->addWidget(orderCount);
    boardSummary->addStretch();
    boardLayout->addLayout(boardSummary);

    auto *orderTable = new QTableWidget(boardPage);
    orderTable->setObjectName(QStringLiteral("familyOrderTable"));
    orderTable->setColumnCount(5);
    orderTable->setHorizontalHeaderLabels({QStringLiteral("家人"), QStringLiteral("菜品"), QStringLiteral("状态"), QStringLiteral("点菜时间"), QStringLiteral("编号")});
    orderTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    orderTable->setSelectionMode(QAbstractItemView::SingleSelection);
    orderTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    orderTable->setAlternatingRowColors(true);
    orderTable->setShowGrid(false);
    orderTable->verticalHeader()->setVisible(false);
    orderTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    orderTable->setColumnHidden(4, true);
    orderTable->setIconSize(QSize(30, 30));
    orderTable->verticalHeader()->setDefaultSectionSize(48);
    orderTable->setMinimumHeight(160);
    boardLayout->addWidget(orderTable, 1);
    auto *stockNotice = new QLabel(QStringLiteral("标记完成只更新订单进度，不自动扣库存；请在菜谱烹饪或消耗记录中登记实际用量。"), boardPage);
    stockNotice->setObjectName(QStringLiteral("orderStockNotice"));
    stockNotice->setWordWrap(true);
    boardLayout->addWidget(stockNotice);
    auto *boardButtons = new QHBoxLayout;
    boardButtons->setSpacing(9);
    auto *start = new QPushButton(QStringLiteral("开始制作"), boardPage);
    start->setObjectName(QStringLiteral("orderSoft"));
    auto *done = new QPushButton(QStringLiteral("标记完成"), boardPage);
    done->setObjectName(QStringLiteral("orderPrimary"));
    boardButtons->addWidget(start);
    boardButtons->addWidget(done);
    boardButtons->addStretch();
    boardLayout->addLayout(boardButtons);
    tabs->addTab(boardPage, QStringLiteral("订单看板"));

    /* ---------- 管理菜单 ---------- */
    auto *menuPage = new QWidget(tabs);
    auto *menuLayout = new QVBoxLayout(menuPage);
    menuLayout->setContentsMargins(18, 18, 18, 18);
    menuLayout->setSpacing(10);
    auto *menuHint = new QLabel(QStringLiteral("维护今天可点的菜。订单状态仅跟踪制作进度；实际用量请在菜谱烹饪或消耗记录中登记。"), menuPage);
    menuHint->setWordWrap(true);
    menuHint->setObjectName(QStringLiteral("orderHint"));
    menuLayout->addWidget(menuHint);
    auto *menuEditor = new QListWidget(menuPage);
    menuEditor->setObjectName(QStringLiteral("dishList"));
    menuEditor->setIconSize(QSize(40, 40));
    menuEditor->setSpacing(2);
    fillDishList(menuEditor, DatabaseManager::listMenuDishes());
    menuLayout->addWidget(menuEditor, 1);
    auto *newDish = new QLineEdit(menuPage);
    newDish->setPlaceholderText(QStringLiteral("输入菜名，例如：清蒸鲈鱼"));
    auto *addDish = new QPushButton(QStringLiteral("加入菜单"), menuPage);
    addDish->setObjectName(QStringLiteral("orderSoft"));
    auto *removeDish = new QPushButton(QStringLiteral("移除选中"), menuPage);
    removeDish->setObjectName(QStringLiteral("orderDanger"));
    auto *menuButtons = new QHBoxLayout;
    menuButtons->addWidget(newDish, 1);
    menuButtons->addWidget(addDish);
    menuButtons->addWidget(removeDish);
    menuLayout->addLayout(menuButtons);
    auto *saveMenu = new QPushButton(QStringLiteral("保存今日菜单"), menuPage);
    saveMenu->setObjectName(QStringLiteral("orderPrimary"));
    saveMenu->setCursor(Qt::PointingHandCursor);
    saveMenu->setMinimumHeight(38);
    menuLayout->addWidget(saveMenu, 0, Qt::AlignRight);
    tabs->addTab(menuPage, QStringLiteral("管理菜单"));

    auto syncOrderActions = [orderTable, start, done] {
        const int row = orderTable->currentRow();
        const auto *state = row >= 0 ? orderTable->item(row, 2) : nullptr;
        start->setEnabled(state && state->text() == QStringLiteral("待制作"));
        done->setEnabled(state && state->text() == QStringLiteral("制作中"));
    };
    connect(orderTable, &QTableWidget::itemSelectionChanged, this, syncOrderActions);
    auto refreshBoard = [orderTable, orderCount, syncOrderActions] {
        orderTable->clearSpans();
        orderTable->setRowCount(0);
        const auto orders = DatabaseManager::listFamilyOrders();
        orderCount->setText(QStringLiteral("共 %1 单").arg(orders.size()));
        for (const auto &item : orders) {
            const int row = orderTable->rowCount();
            orderTable->insertRow(row);
            const QList<QString> values = {item.memberName, item.dishName, item.status, item.orderedAt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm")), QString::number(item.id)};
            for (int col = 0; col < values.size(); ++col) orderTable->setItem(row, col, new QTableWidgetItem(values.at(col)));
            orderTable->item(row, 1)->setIcon(DishIcons::iconFor(item.dishName, 30));
            if (item.status == QStringLiteral("已完成")) orderTable->item(row, 2)->setForeground(QColor("#5A7C44"));
            else if (item.status == QStringLiteral("制作中")) orderTable->item(row, 2)->setForeground(QColor("#C9822B"));
        }
        if (orderTable->rowCount() == 0) {
            orderTable->setRowCount(1);
            auto *empty = new QTableWidgetItem(QStringLiteral("还没有点菜订单"));
            empty->setTextAlignment(Qt::AlignCenter);
            empty->setForeground(QColor("#8B7460"));
            orderTable->setItem(0, 0, empty);
            orderTable->setSpan(0, 0, 1, 5);
        }
        syncOrderActions();
    };
    refreshBoard();
    m_innerStack->addWidget(page);
    m_innerStack->setCurrentWidget(page);
    connect(back, &QPushButton::clicked, this, &FamilyPreferencePage::showListPage);

    connect(order, &QPushButton::clicked, this, [this, member, menu, tabs, refreshBoard] {
        if (member->currentIndex() < 0 || !menu->currentItem()) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请先添加家人并选择菜品"), Feedback::Kind::Warning); return; }
        const QString conflict = allergyConflict(menu->currentItem()->text());
        if (!conflict.isEmpty()) { Feedback::show(this, QStringLiteral("过敏风险，已阻止点菜"), conflict, Feedback::Kind::Warning); return; }
        QString error;
        if (!DatabaseManager::addFamilyOrder(member->currentText(), menu->currentItem()->text(), &error)) { Feedback::show(this, QStringLiteral("点菜失败"), error, Feedback::Kind::Warning); return; }
        refreshBoard();
        tabs->setCurrentIndex(1);
        Feedback::show(this, QStringLiteral("点菜成功"), QStringLiteral("订单已提交，现在可以在订单看板查看进度。"), Feedback::Kind::Success);
    });

    auto updateOrder = [this, orderTable, refreshBoard](const QString &status) {
        const int row = orderTable->currentRow();
        if (row < 0 || !orderTable->item(row, 4)) { Feedback::show(this, QStringLiteral("还差一步"), QStringLiteral("请选择一条订单"), Feedback::Kind::Warning); return; }
        QString error;
        if (!DatabaseManager::updateFamilyOrderStatus(orderTable->item(row, 4)->text().toInt(), status, &error)) { Feedback::show(this, QStringLiteral("更新失败"), error, Feedback::Kind::Warning); return; }
        refreshBoard();
    };
    connect(start, &QPushButton::clicked, this, [updateOrder] { updateOrder(QStringLiteral("制作中")); });
    connect(done, &QPushButton::clicked, this, [updateOrder] { updateOrder(QStringLiteral("已完成")); });

    connect(addDish, &QPushButton::clicked, this, [this, newDish, menuEditor] {
        const QString dish = newDish->text().trimmed();
        if (dish.isEmpty()) return;
        const QString conflict = allergyConflict(dish);
        if (!conflict.isEmpty()) { Feedback::show(this, QStringLiteral("过敏风险，无法加入菜单"), conflict, Feedback::Kind::Warning); return; }
        for (int i = 0; i < menuEditor->count(); ++i) {
            if (menuEditor->item(i)->text() == dish) { Feedback::show(this, QStringLiteral("菜单提示"), QStringLiteral("菜单中已有这道菜"), Feedback::Kind::Warning); return; }
        }
        menuEditor->addItem(makeDishItem(dish));
        newDish->clear();
    });
    connect(removeDish, &QPushButton::clicked, this, [menuEditor] { delete menuEditor->takeItem(menuEditor->currentRow()); });
    connect(saveMenu, &QPushButton::clicked, this, [this, menuEditor, menu, order, syncMenuState] {
        QStringList dishes;
        for (int i = 0; i < menuEditor->count(); ++i) dishes << menuEditor->item(i)->text();
        if (dishes.isEmpty()) { Feedback::show(this, QStringLiteral("菜单提示"), QStringLiteral("今日菜单至少保留一道菜"), Feedback::Kind::Warning); return; }
        for (const QString &dish : dishes) {
            const QString conflict = allergyConflict(dish);
            if (!conflict.isEmpty()) { Feedback::show(this, QStringLiteral("菜单需要核实"), conflict, Feedback::Kind::Warning); return; }
        }
        QString error;
        if (!DatabaseManager::saveMenuDishes(dishes, &error)) { Feedback::show(this, QStringLiteral("保存失败"), error, Feedback::Kind::Warning); return; }
        fillDishList(menu, dishes);
        syncMenuState();
        order->setEnabled(menu->count() > 0);
        Feedback::show(this, QStringLiteral("已保存"), QStringLiteral("今日菜单已更新。"), Feedback::Kind::Success);
    });
}
