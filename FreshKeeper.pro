QT += widgets sql network

CONFIG += c++17 warn_on
TEMPLATE = app
TARGET = FreshKeeper

RESOURCES += resources/resources.qrc

win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    database/database_manager.cpp \
    pages/base_page.cpp \
    pages/home_page.cpp \
    pages/ingredient_page.cpp \
    pages/recipe_page.cpp \
    pages/record_page.cpp \
    pages/inventory_overview_page.cpp \
    pages/family_preference_page.cpp \
    pages/energy_page.cpp \
    services/deepseek_client.cpp \
    ui/feedback.cpp \
    dialogs/ai_assistant_dialog.cpp \
    dialogs/cooking_game_dialog.cpp \
    dialogs/inventory_overview_dialog.cpp

HEADERS += \
    mainwindow.h \
    database/database_manager.h \
    database/models.h \
    pages/base_page.h \
    pages/home_page.h \
    pages/ingredient_page.h \
    pages/recipe_page.h \
    pages/record_page.h \
    pages/inventory_overview_page.h \
    pages/family_preference_page.h \
    pages/energy_page.h \
    services/deepseek_client.h \
    ui/feedback.h \
    dialogs/ai_assistant_dialog.h \
    dialogs/cooking_game_dialog.h \
    dialogs/inventory_overview_dialog.h

