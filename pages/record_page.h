#pragma once

#include "base_page.h"

class RecordPage : public BasePage {
    Q_OBJECT

public:
    explicit RecordPage(QWidget *parent = nullptr);
    void refreshData() override;

private:
    class QComboBox *m_ingredientCombo = nullptr;
    class QDoubleSpinBox *m_quantitySpin = nullptr;
    class QTableWidget *m_table = nullptr;
    class QLabel *m_normalLabel = nullptr;
    class QLabel *m_discardLabel = nullptr;
    class QLabel *m_stockHint = nullptr;
    class QLabel *m_unitLabel = nullptr;
    class QLabel *m_recordCount = nullptr;
    class QComboBox *m_filterCombo = nullptr;
    class QComboBox *m_timeFilter = nullptr;
    class QPushButton *m_useButton = nullptr;
    class QPushButton *m_discardButton = nullptr;
    void makeRecord(const QString &type);
    void exportRecords();
    void syncIngredientQuantityLimit();
};
