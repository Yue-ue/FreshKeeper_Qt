#pragma once

#include "base_page.h"

class HomePage : public BasePage {
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);
    void refreshData() override;

signals:
    void navigateRequested(int pageIndex);

private:
    class QLabel *m_totalLabel = nullptr;
    class QLabel *m_expiringLabel = nullptr;
    class QLabel *m_expiredLabel = nullptr;
    class QLabel *m_usedUpLabel = nullptr;
    class QLabel *m_hintLabel = nullptr;
    class QListWidget *m_priorityList = nullptr;
};
