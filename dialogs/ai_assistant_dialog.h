#pragma once

#include <QDialog>

class QLabel;
class QTextBrowser;
class QPushButton;
class DeepSeekClient;

class AiAssistantDialog : public QDialog {
    Q_OBJECT
public:
    explicit AiAssistantDialog(QWidget *parent = nullptr);

signals:
    void backRequested();

private:
    QString inventoryText() const;
    void requestPlan(int days);

    QLabel *m_status = nullptr;
    QTextBrowser *m_output = nullptr;
    QPushButton *m_todayButton = nullptr;
    QPushButton *m_threeDayButton = nullptr;
    QPushButton *m_sevenDayButton = nullptr;
    QPushButton *m_historyButton = nullptr;
    int m_requestedDays = 1;
    DeepSeekClient *m_client = nullptr;
};
