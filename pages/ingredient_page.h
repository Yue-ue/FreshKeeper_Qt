#pragma once

#include "base_page.h"

class IngredientPage : public BasePage {
    Q_OBJECT

public:
    explicit IngredientPage(QWidget *parent = nullptr);
    void refreshData() override;

private:
    void buildUi();
    void clearForm();
    void loadSelectedRow(int row);
    void showError(const QString &message);
    void exportInventory();
    class QLineEdit *m_searchEdit = nullptr;
    class QComboBox *m_categoryFilter = nullptr;
    class QLineEdit *m_nameEdit = nullptr;
    class QComboBox *m_categoryCombo = nullptr;
    class QDoubleSpinBox *m_quantitySpin = nullptr;
    class QComboBox *m_unitCombo = nullptr;
    class QDateEdit *m_expiryEdit = nullptr;
    class QTableWidget *m_table = nullptr;
    int m_editingId = -1;
};
