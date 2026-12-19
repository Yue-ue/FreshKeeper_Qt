#pragma once

#include "base_page.h"

class QComboBox;
class QLabel;
class QStackedWidget;
class QTableWidget;

class FoodLibraryPage : public BasePage {
    Q_OBJECT

public:
    explicit FoodLibraryPage(QWidget *parent = nullptr);
    void refreshData() override;

private:
    QWidget *createRecordView(const QString &title, QComboBox **timeFilter,
                              QTableWidget **table, QLabel **countLabel);
    void refreshRecordTable(QTableWidget *table, QComboBox *timeFilter,
                            QLabel *countLabel, const QString &recordType);

    QStackedWidget *m_contentStack = nullptr;
    QTableWidget *m_inventoryTable = nullptr;
    QLabel *m_inventoryCount = nullptr;
    QTableWidget *m_consumptionTable = nullptr;
    QTableWidget *m_discardTable = nullptr;
    QComboBox *m_consumptionTimeFilter = nullptr;
    QComboBox *m_discardTimeFilter = nullptr;
    QLabel *m_consumptionCount = nullptr;
    QLabel *m_discardCount = nullptr;
};
