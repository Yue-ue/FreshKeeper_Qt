#pragma once

#include "base_page.h"
#include "../database/models.h"

class QLabel;
class QGridLayout;
class QStackedWidget;
class QWidget;

class FamilyPreferencePage : public BasePage {
    Q_OBJECT
public:
    explicit FamilyPreferencePage(QWidget *parent = nullptr);
    void refreshData() override;

private:
    void showPersonDialog(int id = -1);
    void removePerson(int id);
    void openOrderDialog();
    void showListPage();
    QWidget *createPersonCard(const FamilyPreference &item);
    QGridLayout *m_cardsLayout = nullptr;
    class LedgerBand *m_countLabel = nullptr;
    QStackedWidget *m_innerStack = nullptr;
};
