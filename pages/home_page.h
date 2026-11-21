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
    void setStrip(int index, const QString &left, const QString &right,
                  const QString &tone);
    class LedgerBand *m_dailyRecommendation = nullptr;
    class QLabel *m_stripLeft[3] = {nullptr, nullptr, nullptr};
    class QLabel *m_stripRight[3] = {nullptr, nullptr, nullptr};
    class QPushButton *m_stripButtons[3] = {nullptr, nullptr, nullptr};
    // 每日推荐轮换状态：池子按当前库存实时计算，同一天基准稳定，点「换一批」向后翻一组
    QDate m_recommendationDay;
    int m_recommendationOffset = 0;
};
