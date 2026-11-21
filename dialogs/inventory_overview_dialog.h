#pragma once

#include <QDialog>

class QLabel;
class QTableWidget;

class InventoryOverviewDialog : public QDialog {
    Q_OBJECT
public:
    explicit InventoryOverviewDialog(int filterType, QWidget *parent = nullptr);

private:
    void loadData();
    int m_filterType = 0;
    QLabel *m_summary = nullptr;
    QTableWidget *m_table = nullptr;
};
