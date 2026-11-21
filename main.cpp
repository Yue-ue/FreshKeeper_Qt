#include <QApplication>
#include <QFont>

#include "database/database_manager.h"
#include "mainwindow.h"
#include "ui/feedback.h"
#include "ui/theme.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("食光里"));
    app.setOrganizationName(QStringLiteral("FreshKeeperTeam"));
    QFont appFont(QStringLiteral("Microsoft YaHei UI"));
    appFont.setHintingPreference(QFont::PreferNoHinting);
    app.setFont(appFont);
    Theme::apply(&app);

    if (!DatabaseManager::initialize()) {
        Feedback::show(nullptr, QStringLiteral("数据库初始化失败"), DatabaseManager::lastError(), Feedback::Kind::Warning);
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
