#pragma once

#include "base_page.h"
#include <QDate>

#include "../database/models.h"

class HomePage : public BasePage {
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);
    void refreshData() override;

signals:
    void navigateRequested(int pageIndex);
    void aiAssistantRequested();
    void energyRequested();
    void inventoryOverviewRequested(int filterType);

private:
    void updateDailyRecommendation(const QList<Ingredient> &items);
    class QLabel *m_totalLabel = nullptr;
    class QLabel *m_expiringLabel = nullptr;
    class QLabel *m_expiredLabel = nullptr;
    class QLabel *m_usedUpLabel = nullptr;
    class QLabel *m_hintLabel = nullptr;
    class QListWidget *m_priorityList = nullptr;
    class QLabel *m_dailyRecommendation = nullptr;
    class QLabel *m_dailyReason = nullptr;
    QDate m_recommendationDate;
};
