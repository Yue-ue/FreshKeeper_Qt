#include "database_manager.h"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

QString DatabaseManager::s_lastError;
QString DatabaseManager::s_databasePath;

bool DatabaseManager::initialize() {
    constexpr auto connectionName = "fresh_keeper_connection";

    if (QSqlDatabase::contains(connectionName)) {
        return createTables();
    }

    const QString appDataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(appDataDirectory)) {
        s_lastError = QStringLiteral("无法创建应用数据目录：%1").arg(appDataDirectory);
        return false;
    }

    s_databasePath = QDir(appDataDirectory).filePath("fresh_keeper.db");
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(s_databasePath);

    if (!db.open()) {
        s_lastError = db.lastError().text();
        return false;
    }

    return createTables();
}

QSqlDatabase DatabaseManager::database() {
    return QSqlDatabase::database("fresh_keeper_connection");
}

QString DatabaseManager::lastError() {
    return s_lastError;
}

QString DatabaseManager::databasePath() {
    return s_databasePath;
}

QList<Ingredient> DatabaseManager::listIngredients(const QString &keyword) {
    QList<Ingredient> result;
    QSqlQuery query(database());
    query.prepare("SELECT id, name, category, quantity, unit, expiry_date FROM ingredients "
                  "WHERE name LIKE :keyword ORDER BY expiry_date ASC, id DESC");
    query.bindValue(":keyword", "%" + keyword.trimmed() + "%");
    if (!query.exec()) { s_lastError = query.lastError().text(); return result; }
    while (query.next()) {
        Ingredient item;
        item.id = query.value(0).toInt(); item.name = query.value(1).toString();
        item.category = query.value(2).toString(); item.quantity = query.value(3).toDouble();
        item.unit = query.value(4).toString(); item.expiryDate = QDate::fromString(query.value(5).toString(), Qt::ISODate);
        result.append(item);
    }
    return result;
}

bool DatabaseManager::addIngredient(const Ingredient &item, QString *error) {
    QSqlQuery query(database());
    query.prepare("INSERT INTO ingredients(name, category, quantity, unit, expiry_date) VALUES (:name,:category,:quantity,:unit,:expiry_date)");
    query.bindValue(":name", item.name.trimmed()); query.bindValue(":category", item.category.trimmed());
    query.bindValue(":quantity", item.quantity); query.bindValue(":unit", item.unit);
    query.bindValue(":expiry_date", item.expiryDate.toString(Qt::ISODate));
    if (query.exec()) return true;
    s_lastError = query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::updateIngredient(const Ingredient &item, QString *error) {
    QSqlQuery query(database());
    query.prepare("UPDATE ingredients SET name=:name, category=:category, quantity=:quantity, unit=:unit, expiry_date=:expiry_date WHERE id=:id");
    query.bindValue(":id", item.id); query.bindValue(":name", item.name.trimmed()); query.bindValue(":category", item.category.trimmed());
    query.bindValue(":quantity", item.quantity); query.bindValue(":unit", item.unit); query.bindValue(":expiry_date", item.expiryDate.toString(Qt::ISODate));
    if (query.exec()) return true;
    s_lastError = query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::removeIngredient(int id, QString *error) {
    QSqlQuery query(database()); query.prepare("DELETE FROM ingredients WHERE id=:id"); query.bindValue(":id", id);
    if (query.exec()) return true;
    s_lastError = query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::createTables() {
    const QStringList statements = {
        "CREATE TABLE IF NOT EXISTS ingredients ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "name TEXT NOT NULL, category TEXT NOT NULL, "
        "quantity REAL NOT NULL CHECK(quantity >= 0), "
        "unit TEXT NOT NULL, expiry_date TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS recipes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "name TEXT NOT NULL, description TEXT, steps TEXT)",

        "CREATE TABLE IF NOT EXISTS recipe_items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "recipe_id INTEGER NOT NULL, ingredient_name TEXT NOT NULL, "
        "required_quantity REAL NOT NULL CHECK(required_quantity > 0), "
        "FOREIGN KEY(recipe_id) REFERENCES recipes(id) ON DELETE CASCADE)",

        "CREATE TABLE IF NOT EXISTS consumption_records ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "ingredient_id INTEGER NOT NULL, ingredient_name TEXT NOT NULL, "
        "quantity REAL NOT NULL CHECK(quantity > 0), unit TEXT NOT NULL, "
        "type TEXT NOT NULL CHECK(type IN ('正常消耗', '丢弃')), "
        "record_time TEXT NOT NULL, "
        "FOREIGN KEY(ingredient_id) REFERENCES ingredients(id))"
    };

    QSqlQuery query(database());
    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            s_lastError = query.lastError().text();
            return false;
        }
    }
    return true;
}
