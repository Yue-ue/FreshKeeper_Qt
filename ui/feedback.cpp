#include "feedback.h"

#include <QDialog>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "animation.h"

namespace Feedback {
namespace {
QString iconFor(Kind kind) {
    if (kind == Kind::Warning) return QStringLiteral("!");
    if (kind == Kind::Success) return QStringLiteral("✓");
    return QStringLiteral("i");
}

QString accentFor(Kind kind) {
    // 与 Theme 色板一致：警告琥珀 / 成功草绿 / 提示木色（走查补漏，去掉旧青色）
    if (kind == Kind::Warning) return QStringLiteral("#C9822B");
    if (kind == Kind::Success) return QStringLiteral("#6E9455");
    return QStringLiteral("#8A5F42");
}

QDialog *createDialog(QWidget *parent, const QString &title, const QString &message,
                      Kind kind, QPushButton **primary, QPushButton **secondary = nullptr) {
    auto *dialog = new QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint);
    dialog->setModal(true);
    dialog->setAttribute(Qt::WA_DeleteOnClose, false);
    dialog->setAttribute(Qt::WA_TranslucentBackground);
    dialog->setFixedWidth(440);
    const QString accent = accentFor(kind);
    const QString accentHover = QColor(accent).darker(115).name();
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:transparent;} QFrame#feedbackCard{background:#FFFBF0;border:2px solid #DCC29A;border-radius:18px;}"
        "QLabel#feedbackIcon{background:%1;color:white;border-radius:22px;font-size:24px;font-weight:700;}"
        "QLabel#feedbackTitle{color:#4B392C;font-size:18px;font-weight:700;} QLabel#feedbackMessage{color:#8B7460;font-size:14px;line-height:1.4;}"
        "QPushButton#feedbackPrimary{background:%1;color:#FFFBF0;border:0;border-radius:18px;padding:9px 30px;font-size:14px;font-weight:600;}"
        "QPushButton#feedbackPrimary:hover{background:%2;} QPushButton#feedbackSecondary{background:#F6E7CC;color:#8A5F42;border:1px solid #DCC29A;border-radius:18px;padding:9px 24px;font-size:14px;}"
    ).arg(accent, accentHover));
    auto *root = new QVBoxLayout(dialog); root->setContentsMargins(8, 8, 8, 8);
    auto *card = new QFrame(dialog); card->setObjectName(QStringLiteral("feedbackCard")); root->addWidget(card);
    // 卡片悬浮投影：配合半透明弹窗底，提示卡更有浮起的质感
    auto *cardShadow = new QGraphicsDropShadowEffect(card);
    cardShadow->setBlurRadius(26);
    cardShadow->setOffset(0, 6);
    cardShadow->setColor(QColor(0x3C, 0x23, 0x0A, 90));
    card->setGraphicsEffect(cardShadow);
    auto *layout = new QVBoxLayout(card); layout->setContentsMargins(24, 22, 24, 20); layout->setSpacing(14);
    auto *top = new QHBoxLayout;
    auto *icon = new QLabel(iconFor(kind), card); icon->setObjectName(QStringLiteral("feedbackIcon")); icon->setAlignment(Qt::AlignCenter); icon->setFixedSize(44, 44); top->addWidget(icon);
    auto *titleLabel = new QLabel(title, card); titleLabel->setObjectName(QStringLiteral("feedbackTitle")); titleLabel->setWordWrap(true); top->addWidget(titleLabel, 1); layout->addLayout(top);
    auto *messageLabel = new QLabel(message, card); messageLabel->setObjectName(QStringLiteral("feedbackMessage")); messageLabel->setWordWrap(true); messageLabel->setTextInteractionFlags(Qt::TextSelectableByMouse); layout->addWidget(messageLabel);
    auto *buttons = new QHBoxLayout; buttons->addStretch();
    if (secondary) { *secondary = new QPushButton(QStringLiteral("取消"), card); (*secondary)->setObjectName(QStringLiteral("feedbackSecondary")); buttons->addWidget(*secondary); }
    *primary = new QPushButton(secondary ? QStringLiteral("确定") : QStringLiteral("知道了"), card); (*primary)->setObjectName(QStringLiteral("feedbackPrimary")); (*primary)->setDefault(true); buttons->addWidget(*primary); layout->addLayout(buttons);
    if (parent && parent->window()) { dialog->adjustSize(); dialog->move(parent->window()->frameGeometry().center() - dialog->rect().center()); }
    return dialog;
}
}

void show(QWidget *parent, const QString &title, const QString &message, Kind kind) {
    QPushButton *primary = nullptr;
    auto *dialog = createDialog(parent, title, message, kind, &primary);
    QObject::connect(primary, &QPushButton::clicked, dialog, &QDialog::accept);
    Anim::fadeIn(dialog, 160);  // 弹出淡入
    dialog->exec();
    delete dialog;
}

bool confirm(QWidget *parent, const QString &title, const QString &message) {
    QPushButton *primary = nullptr; QPushButton *secondary = nullptr;
    auto *dialog = createDialog(parent, title, message, Kind::Warning, &primary, &secondary);
    QObject::connect(primary, &QPushButton::clicked, dialog, &QDialog::accept);
    QObject::connect(secondary, &QPushButton::clicked, dialog, &QDialog::reject);
    Anim::fadeIn(dialog, 160);  // 弹出淡入
    const bool accepted = dialog->exec() == QDialog::Accepted;
    delete dialog;
    return accepted;
}
}
