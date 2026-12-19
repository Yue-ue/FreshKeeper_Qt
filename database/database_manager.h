#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QList>
#include <QPair>
#include <QStringList>

#include "models.h"

class DatabaseManager {
public:
    static bool initialize();
    static QSqlDatabase database();
    static QString lastError();
    static QString databasePath();
    static QString canonicalIngredientName(const QString &name);
    static QList<Ingredient> listIngredients(const QString &keyword = {}, bool includeArchived = false, bool *ok = nullptr);
    static bool addIngredient(const Ingredient &ingredient, QString *error = nullptr);
    static bool updateIngredient(const Ingredient &ingredient, QString *error = nullptr);
    static bool removeIngredient(int id, QString *error = nullptr);
    static bool restoreIngredient(int id, QString *error = nullptr);
    static bool recordConsumption(int ingredientId, double quantity, const QString &type, QString *error = nullptr);
    static bool recordRecipeConsumption(const QList<QPair<int, double>> &ingredients, QString *error = nullptr, const QString &recipeName = {});
    static QList<ConsumptionRecord> listConsumptionRecords(bool *ok = nullptr);
    static bool isRecipeFavorite(int recipeId);
    static bool setRecipeFavorite(int recipeId, bool favorite);
    static QList<FamilyPreference> listFamilyPreferences();
    static bool saveFamilyPreference(const FamilyPreference &preference, QString *error = nullptr);
    static bool removeFamilyPreference(int id, QString *error = nullptr);
    static QStringList listMenuDishes();
    static bool saveMenuDishes(const QStringList &dishes, QString *error = nullptr);
    static QList<FamilyOrder> listFamilyOrders();
    static bool addFamilyOrder(const QString &memberName, const QString &dishName, QString *error = nullptr);
    static bool updateFamilyOrderStatus(int id, const QString &status, QString *error = nullptr);
    static int totalPoints();
    static int currentLevel();
    static int pointsToday();
    static QList<PointEvent> listPointEvents(int limit = 100);
    static bool addPointEvent(const QString &eventKey, const QString &eventType, int points, const QString &description, QString *error = nullptr);
    static bool settleDailyBonus(QString *error = nullptr);
    static QList<ShoppingItem> listShoppingItems(QString *error = nullptr);
    static bool saveShoppingItem(const ShoppingItem &item, QString *error = nullptr);
    static bool removeShoppingItem(int id, QString *error = nullptr);
    static bool stockShoppingItem(int id, const QString &category, const QDate &expiry, QString *error = nullptr);
    static bool saveMealPlan(int days, const QString &text, QString *error = nullptr);
    static QString latestMealPlan(int *days = nullptr);

private:
    static bool createTables();
    static bool createTablesInternal();
    static bool normalizeIngredients();
    static QString s_lastError;
    static QString s_databasePath;
};
