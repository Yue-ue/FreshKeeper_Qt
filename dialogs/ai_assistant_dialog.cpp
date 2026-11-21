#include "ai_assistant_dialog.h"

#include <QDate>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../services/deepseek_client.h"

AiAssistantDialog::AiAssistantDialog(QWidget *parent) : QDialog(parent), m_client(new DeepSeekClient(this)) {
    setWindowTitle(QStringLiteral("AI 厨房助手"));
    resize(650, 560);
    setStyleSheet(QStringLiteral("QDialog{background:#f7faf8;} QLabel#title{color:#175c4b;font-size:24px;font-weight:700;} QPushButton{padding:9px 16px;border-radius:8px;background:#e6f2ec;color:#175c4b;border:0;} QPushButton:hover{background:#d4eadd;} QTextBrowser{background:white;border:1px solid #dce9e2;border-radius:8px;padding:12px;font-size:14px;color:#263b34;selection-background-color:#cfe8dc;}"));
    auto *layout = new QVBoxLayout(this); layout->setContentsMargins(24, 22, 24, 22); layout->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("AI 厨房助手"), this); title->setObjectName("title"); layout->addWidget(title);
    auto *intro = new QLabel(QStringLiteral("根据当前库存和到期时间，生成今日建议或 3 天清空计划。原有离线功能不受影响。"), this); intro->setWordWrap(true); intro->setStyleSheet(QStringLiteral("color:#60736b;")); layout->addWidget(intro);
    m_status = new QLabel(this); m_status->setStyleSheet(QStringLiteral("color:#a05a20;")); layout->addWidget(m_status);
    auto *buttons = new QHBoxLayout;
    m_todayButton = new QPushButton(QStringLiteral("今天吃什么"), this); m_threeDayButton = new QPushButton(QStringLiteral("生成 3 天计划"), this);
    buttons->addWidget(m_todayButton); buttons->addWidget(m_threeDayButton); buttons->addStretch(); layout->addLayout(buttons);
    m_output = new QTextBrowser(this); m_output->setOpenExternalLinks(true); m_output->setOpenLinks(true); m_output->setReadOnly(true); m_output->setPlaceholderText(QStringLiteral("点击上方按钮生成建议…")); layout->addWidget(m_output, 1);
    auto *closeButton = new QPushButton(QStringLiteral("返回首页"), this); closeButton->setMaximumWidth(120); layout->addWidget(closeButton, 0, Qt::AlignRight);
    connect(closeButton, &QPushButton::clicked, this, &AiAssistantDialog::backRequested);
    connect(m_todayButton, &QPushButton::clicked, this, [this] { requestPlan(1); });
    connect(m_threeDayButton, &QPushButton::clicked, this, [this] { requestPlan(3); });
    connect(m_client, &DeepSeekClient::completed, this, [this](const QString &text) { m_status->setText(QStringLiteral("生成完成")); m_output->setMarkdown(text); m_todayButton->setEnabled(true); m_threeDayButton->setEnabled(true); });
    connect(m_client, &DeepSeekClient::failed, this, [this](const QString &message) { m_status->setText(message); m_output->setMarkdown(QStringLiteral("**暂时无法连接 AI**\n\n你仍可以在菜谱推荐页面使用离线菜谱和库存匹配功能。")); m_todayButton->setEnabled(true); m_threeDayButton->setEnabled(true); });
    if (!m_client->hasApiKey()) m_status->setText(QStringLiteral("提示：尚未配置 AI Key，当前仍可使用全部离线功能。"));
}

QString AiAssistantDialog::inventoryText() const {
    const auto items = DatabaseManager::listIngredients();
    if (items.isEmpty()) return QStringLiteral("当前没有库存食材。");
    QString result;
    const QDate today = QDate::currentDate();
    for (const auto &item : items) {
        const int days = today.daysTo(item.expiryDate);
        result += QStringLiteral("- %1：%2 %3，到期日期 %4，剩余 %5 天\n")
                .arg(item.name).arg(item.quantity).arg(item.unit).arg(item.expiryDate.toString(QStringLiteral("yyyy-MM-dd"))).arg(days);
    }
    return result;
}

void AiAssistantDialog::requestPlan(int days) {
    m_output->clear(); m_status->setText(QStringLiteral("正在生成，请稍候…")); m_todayButton->setEnabled(false); m_threeDayButton->setEnabled(false);
    m_client->generatePlan(inventoryText(), days);
}
