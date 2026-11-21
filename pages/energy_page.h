#pragma once

#include "base_page.h"

class QLabel;
class QProgressBar;
class QTableWidget;
class QPushButton;

class EnergyPage : public BasePage {
    Q_OBJECT

public:
    explicit EnergyPage(QWidget *parent = nullptr);
    void refreshData() override;

signals:
    void cookingGameRequested();

private:
    void startCookingGame();
    QLabel *m_pointsLabel = nullptr;
    QLabel *m_levelLabel = nullptr;
    QLabel *m_progressLabel = nullptr;
    QLabel *m_rescueLabel = nullptr;
    QLabel *m_cookLabel = nullptr;
    QLabel *m_wasteLabel = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QTableWidget *m_eventsTable = nullptr;
    QPushButton *m_gameButton = nullptr;
};
