#include "theme.h"

#include <QApplication>
#include <QFile>
#include <QPalette>
#include <QStyleFactory>

namespace Theme {

void apply(QApplication *app) {
    if (!app) return;

    // Fusion 对 QSS 的支持最稳定，避免 Windows 原生风格吞掉圆角与描边。
    if (QStyleFactory::keys().contains(QStringLiteral("Fusion"))) {
        app->setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    }

    QFile file(QStringLiteral(":/styles/theme.qss"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app->setStyleSheet(QString::fromUtf8(file.readAll()));
    }

    QPalette palette = app->palette();
    palette.setColor(QPalette::Window, c(Color::Paper));
    palette.setColor(QPalette::WindowText, c(Color::Ink));
    palette.setColor(QPalette::Base, c(Color::Card));
    palette.setColor(QPalette::AlternateBase, c(Color::CardSunken));
    palette.setColor(QPalette::Text, c(Color::Ink));
    palette.setColor(QPalette::Button, c(Color::Card));
    palette.setColor(QPalette::ButtonText, c(Color::Ink));
    palette.setColor(QPalette::Highlight, c(Color::Green));
    palette.setColor(QPalette::HighlightedText, c(Color::Card));
    palette.setColor(QPalette::ToolTipBase, c(Color::Card));
    palette.setColor(QPalette::ToolTipText, c(Color::Ink));
    palette.setColor(QPalette::PlaceholderText, c(Color::InkSoft));
    palette.setColor(QPalette::Disabled, QPalette::Text, c("#B7A792"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, c("#B7A792"));
    app->setPalette(palette);
}

} // namespace Theme
