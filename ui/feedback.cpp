#include "feedback.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace Feedback {
namespace {
QString iconFor(Kind kind) {
    if (kind == Kind::Warning) return QStringLiteral("!");
    if (kind == Kind::Success) return QStringLiteral("✓");
    return QStringLiteral("i");
}

QString accentFor(Kind kind) {
    if (kind == Kind::Warning) return QStringLiteral("#c98661");
    if (kind == Kind::Success) return QStringLiteral("#76a86b");
    return QStringLiteral("#6ca8a0");
}

QDialog *createDialog(QWidget *parent, const QString &title, const QString &message,
                      Kind kind, QPushButton **primary, QPushButton **secondary = nullptr) {
    auto *dialog = new QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint);
    dialog->setModal(true);
    dialog->setAttribute(Qt::WA_DeleteOnClose, false);
    dialog->setAttribute(Qt::WA_TranslucentBackground);
    dialog->setFixedWidth(440);
    const QString accent = accentFor(kind);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:transparent;} QFrame#feedbackCard{background:#fffef9;border:1px solid #ead9cb;border-radius:18px;}"
        "QLabel#feedbackIcon{background:%1;color:white;border-radius:22px;font-size:24px;font-weight:700;}"
        "QLabel#feedbackTitle{color:#704a3c;font-size:18px;font-weight:700;} QLabel#feedbackMessage{color:#806d55;font-size:14px;line-height:1.4;}"
        "QPushButton#feedbackPrimary{background:%1;color:white;border:0;border-radius:9px;padding:9px 30px;font-size:14px;font-weight:600;}"
        "QPushButton#feedbackPrimary:hover{background:#704a3c;} QPushButton#feedbackSecondary{background:#fff5e2;color:#8a5a44;border:1px solid #ead9cb;border-radius:9px;padding:9px 24px;font-size:14px;}"
    ).arg(accent));
    auto *root = new QVBoxLayout(dialog); root->setContentsMargins(8, 8, 8, 8);
    auto *card = new QFrame(dialog); card->setObjectName(QStringLiteral("feedbackCard")); root->addWidget(card);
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
    dialog->exec();
    delete dialog;
}

bool confirm(QWidget *parent, const QString &title, const QString &message) {
    QPushButton *primary = nullptr; QPushButton *secondary = nullptr;
    auto *dialog = createDialog(parent, title, message, Kind::Warning, &primary, &secondary);
    QObject::connect(primary, &QPushButton::clicked, dialog, &QDialog::accept);
    QObject::connect(secondary, &QPushButton::clicked, dialog, &QDialog::reject);
    const bool accepted = dialog->exec() == QDialog::Accepted;
    delete dialog;
    return accepted;
}
}
