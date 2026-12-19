#include "mainwindow.h"

#include <QButtonGroup>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QStackedWidget>
#include <QWidget>
#include <QScrollArea>
#include <QScreen>
#include <QGuiApplication>

#include "pages/home_page.h"
#include "pages/ingredient_page.h"
#include "pages/recipe_page.h"
#include "pages/food_library_page.h"
#include "pages/inventory_overview_page.h"
#include "pages/family_preference_page.h"
#include "pages/energy_page.h"
#include "dialogs/ai_assistant_dialog.h"
#include "dialogs/cooking_game_dialog.h"
#include "ui/animation.h"
#include "ui/backdrop.h"
#include "ui/ornament.h"
#include "ui/page_stack.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    buildUi();
    switchToPage(0);
    refreshAllPages();
}

void MainWindow::buildUi() {
    setWindowTitle(QStringLiteral("食光里"));
    const QScreen *display = QGuiApplication::primaryScreen();
    const QRect available = display ? display->availableGeometry() : QRect(0, 0, 1280, 800);
    resize(qMin(Backdrop::WIN_W + 4, qMax(640, available.width() - 40)),
           qMin(Backdrop::WIN_H + 4, qMax(480, available.height() - 80)));
    setMinimumSize(640, 480);

    // 整幅手绘厨房底图作为窗口背景，所有控件浮在画面上。
    auto *viewport = new QScrollArea(this);
    viewport->setWidgetResizable(false);
    viewport->setAlignment(Qt::AlignCenter);
    viewport->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    viewport->setFrameShape(QFrame::NoFrame);
    viewport->setStyleSheet(QStringLiteral("QScrollArea{background:#2E2114;border:0;}"));
    auto *central = new BackdropWidget;
    central->setFixedSize(Backdrop::WIN_W, Backdrop::WIN_H);
    viewport->setWidget(central);
    setCentralWidget(viewport);
    m_backdrop = central;

    // 页面容器：铺满窗口、完全透明，页面内容按底图坐标落位。
    m_pageStack = new PageStack(central);
    m_pageStack->setObjectName(QStringLiteral("pageStack"));
    m_pageStack->setGeometry(0, 0, Backdrop::WIN_W, Backdrop::WIN_H);
    // 注意：这里绝不能设 WA_TransparentForMouseEvents —— 该属性会连同所有子控件
    // 一起屏蔽鼠标事件，页面里的按钮/输入框/表格会全部点不动。
    // 导航挂牌已 raise() 到页面之上，不需要靠穿透来点。 

    m_homePage = new HomePage(m_pageStack);
    m_ingredientPage = new IngredientPage(m_pageStack);
    m_recipePage = new RecipePage(m_pageStack);
    m_foodLibraryPage = new FoodLibraryPage(m_pageStack);
    m_familyPage = new FamilyPreferencePage(m_pageStack);
    m_energyPage = new EnergyPage(m_pageStack);
    m_inventoryOverviewPage = new InventoryOverviewPage(m_pageStack);
    m_aiPage = new AiAssistantDialog(m_pageStack);
    m_cookingGamePage = new CookingGameDialog(m_pageStack);
    m_cookingGamePage->setWindowFlags(Qt::Window);
    m_cookingGamePage->setWindowTitle(QStringLiteral("烹饪小游戏"));
    m_pageStack->addWidget(m_homePage);
    m_pageStack->addWidget(m_ingredientPage);
    m_pageStack->addWidget(m_foodLibraryPage);
    m_pageStack->addWidget(m_recipePage);
    m_pageStack->addWidget(m_familyPage);
    m_pageStack->addWidget(m_energyPage);
    m_pageStack->addWidget(m_inventoryOverviewPage);

    // 顶部匾额/丝带标题：首页显示店名，其余页显示页名
    m_bandTitle = new GoldOutlineLabel(QStringLiteral("食  光  里"), central);
    m_bandTitle->setObjectName(QStringLiteral("homeTitle"));
    m_bandTitle->setProperty("goldOutline", true);
    m_bandTitle->setGeometry(Backdrop::winRect(Backdrop::titlePlaque()));
    m_bandTitle->setAlignment(Qt::AlignCenter);
    m_bandTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_bandSubtitle = new RibbonLabel(QStringLiteral("把一日三餐放在心上"), central);
    m_bandSubtitle->setObjectName(QStringLiteral("homeSubtitle"));
    m_bandSubtitle->setProperty("goldOutline", true);
    m_bandSubtitle->anchorCenterIn(Backdrop::winRect(Backdrop::subtitleRect()));
    m_bandSubtitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    // 副标题压在灯串上，加投影保证可读
    auto *subtitleShadow = new QGraphicsDropShadowEffect(m_bandSubtitle);
    subtitleShadow->setBlurRadius(6);
    subtitleShadow->setOffset(0, 1);
    subtitleShadow->setColor(QColor(0x2A, 0x1A, 0x08, 200));
    m_bandSubtitle->setGraphicsEffect(subtitleShadow);

    // 六个挂牌导航：左右各三枚，浮在页面之上
    m_navigationGroup = new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);
    const QStringList labels = {QStringLiteral("首  页"), QStringLiteral("食材管理"),
                                QStringLiteral("食材库"), QStringLiteral("菜谱推荐"),
                                QStringLiteral("家人爱吃"), QStringLiteral("食光小屋")};
    for (int i = 0; i < labels.size(); ++i) {
        auto *button = new PlaqueButton(labels.at(i), central);
        button->setGeometry(Backdrop::winRect(Backdrop::navPlaque(i)));
        m_navigationGroup->addButton(button, i);
    }
    // 导航需要盖在页面之上，单独提升层级
    for (auto *button : m_navigationGroup->buttons()) button->raise();

    connect(m_navigationGroup, &QButtonGroup::idClicked, this, &MainWindow::switchToPage);
    connect(m_homePage, &HomePage::navigateRequested, this, &MainWindow::switchToPage);
    connect(m_homePage, &HomePage::aiAssistantRequested, this, [this] { m_aiPage->show(); Anim::fadeIn(m_aiPage, 220); m_aiPage->raise(); m_aiPage->activateWindow(); });
    connect(m_homePage, &HomePage::energyRequested, this, [this] { switchToPage(5); });
    connect(m_aiPage, &AiAssistantDialog::backRequested, m_aiPage, &AiAssistantDialog::close);
    connect(m_energyPage, &EnergyPage::cookingGameRequested, this, [this] { m_cookingGamePage->resetGame(); m_cookingGamePage->show(); Anim::fadeIn(m_cookingGamePage, 240); m_cookingGamePage->raise(); m_cookingGamePage->activateWindow(); });
    connect(m_cookingGamePage, &CookingGameDialog::backRequested, m_cookingGamePage, &CookingGameDialog::close);
    connect(m_homePage, &HomePage::inventoryOverviewRequested, this, [this](int filterType) { m_inventoryOverviewPage->setFilterType(filterType); switchToPage(6); });
    connect(m_inventoryOverviewPage, &InventoryOverviewPage::backRequested, this, [this] { switchToPage(0); });
}

void MainWindow::switchToPage(int index) {
    if (index < 0 || index >= m_pageStack->count()) {
        return;
    }
    m_pageStack->setCurrentIndex(index);
    // 不对整页应用 QGraphicsOpacityEffect。页面包含透明 QLabel 与复杂 QSS，
    // Windows 合成期间整页效果可能让子控件出现透明/未重绘现象；直接切页保证内容稳定绘制。
    if (m_backdrop) m_backdrop->setPage(index);
    // 顶部丝带换页名（页码与导航一致；6/7/8 是总览与弹窗，不单独命名）
    if (m_bandTitle) {
        static const QStringList bandNames = {
            QStringLiteral("食  光  里"), QStringLiteral("食材管理"), QStringLiteral("食材库"),
            QStringLiteral("菜谱推荐"),   QStringLiteral("家人爱吃"), QStringLiteral("食光小屋"),
            QStringLiteral("食  光  里")};
        m_bandTitle->setText(bandNames.value(index, QStringLiteral("食  光  里")));
        m_bandTitle->setProperty("goldOutline", index == 0);
        m_bandTitle->update();
    }
    // 店名副标题只在首页显示
    if (m_bandSubtitle) m_bandSubtitle->setVisible(index == 0);
    if (index == 0) m_homePage->refreshData();
    if (index == 1) m_ingredientPage->refreshData();
    if (index == 2) m_foodLibraryPage->refreshData();
    if (index == 3) m_recipePage->refreshData();
    if (index == 4) m_familyPage->refreshData();
    if (index == 5) m_energyPage->refreshData();
    if (index == 6) m_inventoryOverviewPage->refreshData();
    if (auto *button = m_navigationGroup->button(index)) {
        button->setChecked(true);
    }
}

void MainWindow::refreshAllPages() {
    m_homePage->refreshData();
    m_ingredientPage->refreshData();
    m_recipePage->refreshData();
    m_foodLibraryPage->refreshData();
    m_familyPage->refreshData();
    m_energyPage->refreshData();
    m_inventoryOverviewPage->refreshData();
}
