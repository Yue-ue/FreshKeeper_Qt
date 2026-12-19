#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>

struct Ingredient {
    int id = -1;
    QString name;
    QString category;
    double quantity = 0;
    QString unit;
    QDate expiryDate;
    QString photoPath;
    bool archived = false;
};

struct ShoppingItem {
    int id = -1;
    QString name;
    double quantity = 1;
    QString unit;
    QString source;
    bool purchased = false;
    bool stocked = false;
};

struct Recipe {
    int id = -1;
    QString name;
    QString description;
    QString steps;
};

struct RecipeItem {
    int id = -1;
    int recipeId = -1;
    QString ingredientName;
    double requiredQuantity = 0;
};

struct ConsumptionRecord {
    int id = -1;
    int ingredientId = -1;
    QString ingredientName;
    double quantity = 0;
    QString unit;
    QString type;
    QDateTime recordTime;
};

struct FamilyPreference {
    int id = -1;
    QString memberName;
    QString favoriteDishes;
    QString taste;
    QString allergies;
    QString dislikes;
    QString notes;
};

struct FamilyOrder {
    int id = -1;
    QString memberName;
    QString dishName;
    QString status;
    QDateTime orderedAt;
};

struct PointEvent {
    int id = -1;
    QString eventKey;
    QString eventType;
    int points = 0;
    QString description;
    QDateTime createdAt;
};
