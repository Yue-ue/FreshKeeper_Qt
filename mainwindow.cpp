#include "mainwindow.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "pages/home_page.h"
#include "pages/ingredient_page.h"
#include "pages/recipe_page.h"
#include "pages/record_page.h"
#include "pages/inventory_overview_page.h"
#include "pages/family_preference_page.h"
#include "pages/energy_page.h"
#include "dialogs/ai_assistant_dialog.h"
#include "dialogs/cooking_game_dialog.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    buildUi();
    switchToPage(0);
    refreshAllPages();
}

void MainWindow::buildUi() {
    setWindowTitle(QStringLiteral("食光里"));
    resize(1120, 720);
    setMinimumSize(900, 560);

    auto *central = new QWidget(this);
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sideBar = new QFrame(central);
    sideBar->setObjectName("sideBar");
    sideBar->setFixedWidth(210);
    auto *sideLayout = new QVBoxLayout(sideBar);
    sideLayout->setContentsMargins(18, 24, 18, 18);
    sideLayout->setSpacing(10);

    auto *appName = new QLabel(QStringLiteral("食光里"), sideBar);
    appName->setObjectName("appName");
    auto *appSubtitle = new QLabel(QStringLiteral("把一日三餐放在心上"), sideBar);
    appSubtitle->setObjectName("appSubtitle");
    sideLayout->addWidget(appName);
    sideLayout->addWidget(appSubtitle);
    sideLayout->addSpacing(20);

    m_navigationGroup = new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);
    const QStringList labels = {QStringLiteral("首页"), QStringLiteral("食材管理"),
                                QStringLiteral("消耗记录"), QStringLiteral("菜谱推荐"), QStringLiteral("家人爱吃"), QStringLiteral("食光小屋")};
    for (int i = 0; i < labels.size(); ++i) {
        auto *button = new QPushButton(labels.at(i), sideBar);
        button->setObjectName("navButton");
        button->setCheckable(true);
        button->setMinimumHeight(42);
        m_navigationGroup->addButton(button, i);
        sideLayout->addWidget(button);
    }
    sideLayout->addStretch();
    auto *offlineHint = new QLabel(QStringLiteral("本地离线运行"), sideBar);
    offlineHint->setObjectName("offlineHint");
    sideLayout->addWidget(offlineHint);

    m_pageStack = new QStackedWidget(central);
    m_pageStack->setObjectName("pageStack");
    m_homePage = new HomePage(m_pageStack);
    m_ingredientPage = new IngredientPage(m_pageStack);
    m_recipePage = new RecipePage(m_pageStack);
    m_recordPage = new RecordPage(m_pageStack);
    m_familyPage = new FamilyPreferencePage(m_pageStack);
    m_energyPage = new EnergyPage(m_pageStack);
    m_inventoryOverviewPage = new InventoryOverviewPage(m_pageStack);
    m_aiPage = new AiAssistantDialog(m_pageStack);
    m_aiPage->setWindowFlags(Qt::Widget);
    m_cookingGamePage = new CookingGameDialog(m_pageStack);
    m_pageStack->addWidget(m_homePage);
    m_pageStack->addWidget(m_ingredientPage);
    m_pageStack->addWidget(m_recordPage);
    m_pageStack->addWidget(m_recipePage);
    m_pageStack->addWidget(m_familyPage);
    m_pageStack->addWidget(m_energyPage);
    m_pageStack->addWidget(m_inventoryOverviewPage);
    m_pageStack->addWidget(m_aiPage);
    m_pageStack->addWidget(m_cookingGamePage);

    rootLayout->addWidget(sideBar);
    rootLayout->addWidget(m_pageStack, 1);
    setCentralWidget(central);

    connect(m_navigationGroup, &QButtonGroup::idClicked, this, &MainWindow::switchToPage);
    connect(m_homePage, &HomePage::navigateRequested, this, &MainWindow::switchToPage);
    connect(m_homePage, &HomePage::aiAssistantRequested, this, [this] { switchToPage(7); });
    connect(m_homePage, &HomePage::energyRequested, this, [this] { switchToPage(5); });
    connect(m_aiPage, &AiAssistantDialog::backRequested, this, [this] { switchToPage(0); });
    connect(m_energyPage, &EnergyPage::cookingGameRequested, this, [this] { m_cookingGamePage->resetGame(); switchToPage(8); });
    connect(m_cookingGamePage, &CookingGameDialog::backRequested, this, [this] { switchToPage(5); });
    connect(m_homePage, &HomePage::inventoryOverviewRequested, this, [this](int filterType) { m_inventoryOverviewPage->setFilterType(filterType); switchToPage(6); });
    connect(m_ingredientPage, &IngredientPage::inventoryOverviewRequested, this, [this](int filterType) { m_inventoryOverviewPage->setFilterType(filterType); switchToPage(6); });
    connect(m_inventoryOverviewPage, &InventoryOverviewPage::backRequested, this, [this] { switchToPage(0); });
    setStyleSheet(R"(
        QMainWindow { background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                         stop:0 #e4f2c6, stop:0.48 #d5eef1, stop:1 #f9e1e9); }
        #sideBar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                         stop:0 #dcefbf, stop:0.52 #d5eef1, stop:1 #f7e1e7); }
        #appName { color: #704a3c; font-size: 23px; font-weight: 700; }
        #appSubtitle, #offlineHint { color: #8b7467; font-size: 12px; }
        #navButton { background: transparent; color: #704a3c; border: none; border-radius: 10px;
                     padding: 0 14px; text-align: left; font-size: 15px; }
        #navButton:hover { background: rgba(255,255,255,150); }
        #navButton:checked { background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                              stop:0 #a9ce6e, stop:0.55 #87c6c9, stop:1 #f0b7c9); color: #4d413c; font-weight: 700; }
        #pageStack { background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                         stop:0 #fffef9, stop:0.55 #f9fffb, stop:1 #fff5f8); margin: 18px; border-radius: 16px; }
        #pageTitle { color: #704a3c; font-size: 28px; font-weight: 700; }
        QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox { background: #fbfdfc; border: 1px solid #d7e2dd; border-radius: 7px; padding: 7px 10px; color: #253b34; }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus { border: 2px solid #c98661; background: #fffdf9; }
        QTableWidget { background: white; border: 1px solid #e2ebe7; border-radius: 10px; gridline-color: transparent; selection-background-color: #dcefe7; selection-color: #174d3e; }
        QTableWidget QHeaderView::section { background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                              stop:0 #edf7df, stop:0.5 #e6f5f4, stop:1 #fcebf0); color: #527067; border: 0; border-bottom: 1px solid #dfe9e4; padding: 10px; font-weight: 600; }
        QMessageBox { background: #fffef9; }
        QMessageBox QLabel { color: #263b34; min-width: 0; max-width: 360px; padding: 6px 10px; font-size: 14px; }
        QMessageBox QDialogButtonBox { qproperty-centerButtons: true; }
        QMessageBox QPushButton { background: #8a5a44; color: white; border: 0; border-radius: 8px; padding: 8px 28px; min-width: 74px; }
    )");
}

void MainWindow::switchToPage(int index) {
    if (index < 0 || index >= m_pageStack->count()) {
        return;
    }
    m_pageStack->setCurrentIndex(index);
    if (index == 0) m_homePage->refreshData();
    if (index == 1) m_ingredientPage->refreshData();
    if (index == 2) m_recordPage->refreshData();
    if (index == 3) m_recipePage->refreshData();
    if (index == 4) m_familyPage->refreshData();
    if (index == 5) m_energyPage->refreshData();
    if (index == 6) m_inventoryOverviewPage->refreshData();
    if (index == 8) index = 5;
    if (auto *button = m_navigationGroup->button(index)) {
        button->setChecked(true);
    }
}

void MainWindow::refreshAllPages() {
    m_homePage->refreshData();
    m_ingredientPage->refreshData();
    m_recipePage->refreshData();
    m_recordPage->refreshData();
    m_familyPage->refreshData();
    m_energyPage->refreshData();
    m_inventoryOverviewPage->refreshData();
}
