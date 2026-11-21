#pragma once

#include "base_page.h"

class QLabel;
class QDateEdit;
class QTableWidget;
class QPushButton;
class QFrame;

class InventoryOverviewPage : public BasePage {
    Q_OBJECT
public:
    explicit InventoryOverviewPage(QWidget *parent = nullptr);
    void setFilterType(int filterType);
    void refreshData() override;

signals:
    void backRequested();

private:
    int m_filterType = 0;
    QLabel *m_title = nullptr;
    QLabel *m_summary = nullptr;
    QTableWidget *m_table = nullptr;
    QDateEdit *m_startDate = nullptr;
    QDateEdit *m_endDate = nullptr;
    QLabel *m_dateSeparator = nullptr;
    QPushButton *m_applyDateButton = nullptr;
    QPushButton *m_restoreButton = nullptr;
    QFrame *m_emptyState = nullptr;
    QLabel *m_emptyTitle = nullptr;
    QLabel *m_emptyHint = nullptr;
};
