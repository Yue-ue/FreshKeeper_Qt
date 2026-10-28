#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QList>

#include "models.h"

class DatabaseManager {
public:
    static bool initialize();
    static QSqlDatabase database();
    static QString lastError();
    static QString databasePath();
    static QList<Ingredient> listIngredients(const QString &keyword = {});
    static bool addIngredient(const Ingredient &ingredient, QString *error = nullptr);
    static bool updateIngredient(const Ingredient &ingredient, QString *error = nullptr);
    static bool removeIngredient(int id, QString *error = nullptr);
    static bool recordConsumption(int ingredientId, double quantity, const QString &type, QString *error = nullptr);
    static QList<ConsumptionRecord> listConsumptionRecords();
    static bool isRecipeFavorite(int recipeId);
    static bool setRecipeFavorite(int recipeId, bool favorite);

private:
    static bool createTables();
    static QString s_lastError;
    static QString s_databasePath;
};
