#pragma once
#include <QDialog>
class QTableWidget;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;
class QDateEdit;
class QLabel;
class ShoppingDialog : public QDialog {
public:
    explicit ShoppingDialog(QWidget *parent=nullptr);
private:
    void refresh();
    void clearEditor();
    int selectedId() const;
    QTableWidget *m_table=nullptr;
    QLineEdit *m_name=nullptr;
    QDoubleSpinBox *m_quantity=nullptr;
    QComboBox *m_unit=nullptr;
    QComboBox *m_category=nullptr;
    QDateEdit *m_expiry=nullptr;
    QLabel *m_status=nullptr;
    QLabel *m_summary=nullptr;
    int m_editId=-1;
};
