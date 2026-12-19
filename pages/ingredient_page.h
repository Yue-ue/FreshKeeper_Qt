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
    void choosePhoto();
    QString storePhoto(const QString &sourcePath, QString *error = nullptr) const;
    void updatePhotoPreview();
    void showError(const QString &message);
    void recordSelectedQuantity(const QString &type);
    class QLineEdit *m_nameEdit = nullptr;
    class QComboBox *m_categoryCombo = nullptr;
    class QDoubleSpinBox *m_quantitySpin = nullptr;
    class QComboBox *m_unitCombo = nullptr;
    class QDateEdit *m_expiryEdit = nullptr;
    class QTableWidget *m_table = nullptr;
    class QLabel *m_editorTitle = nullptr;
    class QLabel *m_photoPreview = nullptr;
    class QPushButton *m_saveButton = nullptr;
    class QPushButton *m_photoButton = nullptr;
    class QFrame *m_recordBar = nullptr;
    class QDoubleSpinBox *m_recordQuantitySpin = nullptr;
    class QLabel *m_recordUnitLabel = nullptr;
    class QPushButton *m_lossButton = nullptr;
    class QPushButton *m_discardButton = nullptr;
    QString m_photoPath;
    int m_editingId = -1;
};
