#include "deepseek_client.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QFile>
#include <QUrl>

namespace {
QString configuredApiKey() {
    const QString environmentKey = qEnvironmentVariable("FRESHKEEPER_DEEPSEEK_API_KEY").trimmed();
    if (!environmentKey.isEmpty()) return environmentKey;

    const QStringList locations = {
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/deepseek_api_key.txt"),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/deepseek_api_key.txt"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/deepseek_api_key.txt")
    };
    for (const QString &path : locations) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString fileKey = QString::fromUtf8(file.readAll()).trimmed();
            if (!fileKey.isEmpty()) return fileKey;
        }
    }
    return {};
}
}

DeepSeekClient::DeepSeekClient(QObject *parent) : QObject(parent), m_manager(new QNetworkAccessManager(this)) {}

bool DeepSeekClient::hasApiKey() const {
    return !configuredApiKey().isEmpty();
}

void DeepSeekClient::generatePlan(const QString &inventory, int days) {
    const QString key = configuredApiKey();
    if (key.isEmpty()) {
        emit failed(QStringLiteral("尚未配置 API Key。请设置 FRESHKEEPER_DEEPSEEK_API_KEY，或在应用配置目录放置 deepseek_api_key.txt 后重启 App。"));
        return;
    }

    QNetworkRequest request(QUrl(QStringLiteral("https://api.deepseek.com/chat/completions")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", QByteArray("Bearer ") + key.toUtf8());

    QJsonObject system;
    system[QStringLiteral("role")] = QStringLiteral("system");
    system[QStringLiteral("content")] = QStringLiteral("你是食光里的家庭厨房规划助手。只根据用户提供的库存和到期信息回答，优先照顾家人的口味并减少食材浪费。回答使用温暖、简洁的中文，不编造库存。输出菜名、使用食材、预计时间和理由。");
    QJsonObject user;
    user[QStringLiteral("role")] = QStringLiteral("user");
    user[QStringLiteral("content")] = QStringLiteral("当前库存：\n%1\n请生成 %2 天的饮食安排。优先使用临期食材；如果库存不足，列出还缺少的食材。用编号列表输出。")
            .arg(inventory, QString::number(days));
    QJsonArray messages; messages.append(system); messages.append(user);
    QJsonObject body;
    body[QStringLiteral("model")] = QStringLiteral("deepseek-flash");
    body[QStringLiteral("messages")] = messages;
    body[QStringLiteral("temperature")] = 0.3;
    body[QStringLiteral("max_tokens")] = 1200;
    body[QStringLiteral("stream")] = false;

    QNetworkReply *reply = m_manager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit failed(QStringLiteral("AI 请求失败：%1").arg(reply->errorString()));
            reply->deleteLater();
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(data);
        const QJsonObject root = doc.object();
        const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
        if (choices.isEmpty()) {
            emit failed(QStringLiteral("AI 返回内容为空，请稍后重试。"));
        } else {
            const QString text = choices.first().toObject().value(QStringLiteral("message")).toObject().value(QStringLiteral("content")).toString().trimmed();
            emit text.isEmpty() ? failed(QStringLiteral("AI 没有生成有效计划。")) : completed(text);
        }
        reply->deleteLater();
    });
}
