#pragma once

#include "base_page.h"

class RecordPage : public BasePage {
    Q_OBJECT

public:
    explicit RecordPage(QWidget *parent = nullptr);
    void refreshData() override;
    void setRecordMode(bool discarded);
    QString pageTitle() const;

signals:
    void backToFoodLibraryRequested();

private:
    class QTableWidget *m_table = nullptr;
    class QLabel *m_recordCount = nullptr;
    class QLabel *m_pageTitle = nullptr;
    class QPushButton *m_backButton = nullptr;
    bool m_discardMode = false;
    class QComboBox *m_timeFilter = nullptr;
};
