#pragma once

#include "base_page.h"

class RecipePage : public BasePage {
    Q_OBJECT

public:
    explicit RecipePage(QWidget *parent = nullptr);
    void refreshData() override;

private:
    class QGridLayout *m_cardsLayout = nullptr;
    class QLineEdit *m_searchEdit = nullptr;
    class QComboBox *m_categoryFilter = nullptr;
    class QComboBox *m_favoriteFilter = nullptr;
    class QScrollArea *m_scrollArea = nullptr;
    class QStackedWidget *m_innerStack = nullptr;
    void cookRecipe(int index);
    void showRecipeDetail(int index);
    void showRecipeList();
};
