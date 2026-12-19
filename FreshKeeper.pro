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
    pages/food_library_page.cpp \
    pages/recipe_page.cpp \
    pages/record_page.cpp \
    pages/inventory_overview_page.cpp \
    pages/family_preference_page.cpp \
    pages/energy_page.cpp \
    services/deepseek_client.cpp \
    ui/backdrop.cpp \
    ui/decor.cpp \
    ui/dish_icons.cpp \
    ui/feedback.cpp \
    ui/page_stack.cpp \
    ui/ornament.cpp \
    ui/theme.cpp \
    ui/family_food_safety.cpp \
    dialogs/ai_assistant_dialog.cpp \
    dialogs/shopping_dialog.cpp \
    dialogs/cooking_game_dialog.cpp \
    dialogs/inventory_overview_dialog.cpp

HEADERS += \
    mainwindow.h \
    database/database_manager.h \
    database/models.h \
    pages/base_page.h \
    pages/home_page.h \
    pages/ingredient_page.h \
    pages/food_library_page.h \
    pages/recipe_page.h \
    pages/record_page.h \
    pages/inventory_overview_page.h \
    pages/family_preference_page.h \
    pages/energy_page.h \
    services/deepseek_client.h \
    ui/backdrop.h \
    ui/animation.h \
    ui/decor.h \
    ui/dish_icons.h \
    ui/feedback.h \
    ui/page_stack.h \
    ui/ornament.h \
    ui/theme.h \
    ui/family_food_safety.h \
    ui/csv_export.h \
    dialogs/ai_assistant_dialog.h \
    dialogs/shopping_dialog.h \
    dialogs/cooking_game_dialog.h \
    dialogs/inventory_overview_dialog.h

