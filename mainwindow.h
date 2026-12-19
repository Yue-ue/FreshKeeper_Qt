#pragma once

#include <QMainWindow>

class QButtonGroup;
class QStackedWidget;
class HomePage;
class IngredientPage;
class RecipePage;
class FoodLibraryPage;
class InventoryOverviewPage;
class FamilyPreferencePage;
class EnergyPage;
class AiAssistantDialog;
class CookingGameDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void refreshAllPages();

private:
    void buildUi();
    void switchToPage(int index);

    QStackedWidget *m_pageStack = nullptr;
    class BackdropWidget *m_backdrop = nullptr;
    class QLabel *m_bandTitle = nullptr;
    class RibbonLabel *m_bandSubtitle = nullptr;
    QButtonGroup *m_navigationGroup = nullptr;
    HomePage *m_homePage = nullptr;
    IngredientPage *m_ingredientPage = nullptr;
    RecipePage *m_recipePage = nullptr;
    FoodLibraryPage *m_foodLibraryPage = nullptr;
    InventoryOverviewPage *m_inventoryOverviewPage = nullptr;
    FamilyPreferencePage *m_familyPage = nullptr;
    EnergyPage *m_energyPage = nullptr;
    AiAssistantDialog *m_aiPage = nullptr;
    CookingGameDialog *m_cookingGamePage = nullptr;
};
