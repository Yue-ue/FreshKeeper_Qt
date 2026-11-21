#pragma once

#include <QObject>

class QNetworkAccessManager;

class DeepSeekClient : public QObject {
    Q_OBJECT
public:
    explicit DeepSeekClient(QObject *parent = nullptr);
    void generatePlan(const QString &inventory, int days);
    bool hasApiKey() const;

signals:
    void completed(const QString &text);
    void failed(const QString &message);

private:
    QNetworkAccessManager *m_manager = nullptr;
};
