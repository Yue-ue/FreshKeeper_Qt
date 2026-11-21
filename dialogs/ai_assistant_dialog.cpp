#include "ai_assistant_dialog.h"

#include <QDate>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../services/deepseek_client.h"

AiAssistantDialog::AiAssistantDialog(QWidget *parent) : QDialog(parent), m_client(new DeepSeekClient(this)) {
    setWindowTitle(QStringLiteral("AI 厨房助手"));
    resize(650, 560);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 22);
    layout->setSpacing(12);

    // 头部：厨师帽图标 + 标题 + 说明
    auto *header = new QHBoxLayout;
    header->setSpacing(12);
    auto *badge = new QLabel(this);
    badge->setFixedSize(48, 48);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(QPixmap(QStringLiteral(":/images/deco/deco_compass.png")).scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    badge->setObjectName(QStringLiteral("aiBadge"));
    header->addWidget(badge, 0, Qt::AlignTop);
    auto *titleBox = new QVBoxLayout;
    titleBox->setSpacing(4);
    auto *title = new QLabel(QStringLiteral("AI 厨房助手"), this);
    title->setObjectName(QStringLiteral("dialogTitle"));
    auto *intro = new QLabel(QStringLiteral("根据当前库存和到期时间，生成今日建议或 3 天清空计划。原有离线功能不受影响。"), this);
    intro->setObjectName(QStringLiteral("dialogHint"));
    intro->setWordWrap(true);
    titleBox->addWidget(title);
    titleBox->addWidget(intro);
    header->addLayout(titleBox, 1);
    layout->addLayout(header);
    layout->addSpacing(8);
    layout->addWidget(Decor::stitchedRule(this));
    layout->addSpacing(8);

    // 操作区：两个生成按钮放在浅色提示条里
    auto *actionBar = new QFrame(this);
    actionBar->setObjectName(QStringLiteral("emptyState"));
    auto *actionLayout = new QHBoxLayout(actionBar);
    actionLayout->setContentsMargins(12, 10, 12, 10);
    actionLayout->setSpacing(10);
    m_todayButton = new QPushButton(QStringLiteral("今天吃什么"), actionBar);
    m_todayButton->setObjectName(QStringLiteral("energySoftButton"));
    m_todayButton->setProperty("role", "primary");
    m_todayButton->setCursor(Qt::PointingHandCursor);
    m_todayButton->setMinimumHeight(38);
    m_threeDayButton = new QPushButton(QStringLiteral("生成 3 天计划"), actionBar);
    m_threeDayButton->setProperty("role", "soft");
    m_threeDayButton->setCursor(Qt::PointingHandCursor);
    m_threeDayButton->setMinimumHeight(38);
    actionLayout->addWidget(m_todayButton);
    actionLayout->addWidget(m_threeDayButton);
    auto *actionHint = new QLabel(QStringLiteral("离线时也可以先用菜谱推荐页"), actionBar);
    actionHint->setObjectName(QStringLiteral("dialogHint"));
    actionLayout->addStretch();
    actionLayout->addWidget(actionHint);
    layout->addWidget(actionBar);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("dialogStatus"));
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_output = new QTextBrowser(this);
    m_output->setOpenExternalLinks(true);
    m_output->setOpenLinks(true);
    m_output->setReadOnly(true);
    m_output->setPlaceholderText(QStringLiteral("点击上方按钮生成建议…"));
    layout->addWidget(m_output, 1);

    // 底部：返回首页右对齐（不再通栏）
    auto *footer = new QHBoxLayout;
    footer->addStretch();
    auto *closeButton = new QPushButton(QStringLiteral("返回首页"), this);
    closeButton->setObjectName(QStringLiteral("softButton"));
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setMinimumHeight(38);
    footer->addWidget(closeButton);
    layout->addLayout(footer);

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
