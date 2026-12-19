#include "database_manager.h"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QHash>
#include <QFileInfo>
#include <QMap>
#include <QUuid>
#include <cmath>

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

    QSqlQuery foreignKeys(db);
    if (!foreignKeys.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        s_lastError = foreignKeys.lastError().text();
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

QString DatabaseManager::canonicalIngredientName(const QString &name) {
    const QString trimmed = name.trimmed();
    // 番茄与西红柿视为同一种食材，统一归一为“西红柿”
    if (trimmed == QStringLiteral("番茄")) return QStringLiteral("西红柿");
    return trimmed;
}

QList<Ingredient> DatabaseManager::listIngredients(const QString &keyword, bool includeArchived, bool *ok) {
    if (ok) *ok = false;
    QList<Ingredient> result;
    QSqlQuery query(database());
    query.prepare("SELECT id, name, category, quantity, unit, expiry_date, photo_path, is_archived FROM ingredients "
                  "WHERE name LIKE :keyword AND (:includeArchived=1 OR is_archived=0) ORDER BY is_archived ASC, expiry_date ASC, id DESC");
    query.bindValue(":keyword", "%" + keyword.trimmed() + "%");
    query.bindValue(":includeArchived", includeArchived ? 1 : 0);
    if (!query.exec()) { s_lastError = query.lastError().text(); return result; }
    while (query.next()) {
        Ingredient item;
        item.id = query.value(0).toInt(); item.name = query.value(1).toString();
        item.category = query.value(2).toString(); item.quantity = query.value(3).toDouble();
        item.unit = query.value(4).toString(); item.expiryDate = QDate::fromString(query.value(5).toString(), Qt::ISODate); item.photoPath = query.value(6).toString(); item.archived = query.value(7).toBool();
        result.append(item);
    }
    if (query.lastError().isValid()) { s_lastError = query.lastError().text(); return {}; }
    if (ok) *ok = true;
    return result;
}

bool DatabaseManager::addIngredient(const Ingredient &item, QString *error) {
    const QString name = canonicalIngredientName(item.name);
    const QString category = item.category.trimmed();
    const QString unit = item.unit.trimmed();
    if (name.isEmpty() || category.isEmpty() || unit.isEmpty() || item.quantity <= 0 || !item.expiryDate.isValid()) {
        const QString message = QStringLiteral("请填写有效的名称、分类、数量、单位和保质期");
        s_lastError = message;
        if (error) *error = message;
        return false;
    }
    QSqlDatabase db = database();
    if (!db.transaction()) { if (error) *error = db.lastError().text(); return false; }
    QSqlQuery find(db); find.prepare("SELECT id, quantity, expiry_date, photo_path FROM ingredients WHERE is_archived=0 AND quantity>0 AND lower(name)=lower(:name) AND category=:category AND unit=:unit ORDER BY id LIMIT 1");
    find.bindValue(":name", name); find.bindValue(":category", category); find.bindValue(":unit", unit);
    if (!find.exec()) { db.rollback(); s_lastError=find.lastError().text(); if(error)*error=s_lastError; return false; }
    QSqlQuery query(db);
    if (find.next()) {
        const int id=find.value(0).toInt(); const double quantity=find.value(1).toDouble()+item.quantity; const QDate oldExpiry=QDate::fromString(find.value(2).toString(),Qt::ISODate); const QDate expiry=(oldExpiry.isValid()&&oldExpiry<item.expiryDate)?oldExpiry:item.expiryDate; const QString photo=item.photoPath.isEmpty()?find.value(3).toString():item.photoPath;
        query.prepare("UPDATE ingredients SET quantity=:quantity, expiry_date=:expiry_date, photo_path=:photo_path WHERE id=:id"); query.bindValue(":quantity",quantity); query.bindValue(":expiry_date",expiry.toString(Qt::ISODate)); query.bindValue(":photo_path",photo); query.bindValue(":id",id);
    } else {
        query.prepare("INSERT INTO ingredients(name, category, quantity, unit, expiry_date, photo_path) VALUES (:name,:category,:quantity,:unit,:expiry_date,:photo_path)"); query.bindValue(":name",name); query.bindValue(":category",category); query.bindValue(":quantity",item.quantity); query.bindValue(":unit",unit); query.bindValue(":expiry_date",item.expiryDate.toString(Qt::ISODate)); query.bindValue(":photo_path",item.photoPath);
    }
    if (query.exec() && db.commit()) return true;
    db.rollback(); s_lastError = query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::updateIngredient(const Ingredient &item, QString *error) {
    const QString name = canonicalIngredientName(item.name);
    const QString category = item.category.trimmed();
    const QString unit = item.unit.trimmed();
    if (item.id < 0 || name.isEmpty() || category.isEmpty() || unit.isEmpty() || item.quantity <= 0 || !item.expiryDate.isValid()) {
        const QString message = QStringLiteral("请填写有效的名称、分类、数量、单位和保质期");
        s_lastError = message;
        if (error) *error = message;
        return false;
    }

    QSqlDatabase db = database();
    if (!db.transaction()) { if (error) *error = db.lastError().text(); return false; }
    QSqlQuery duplicate(db);
    duplicate.prepare("SELECT id, quantity, expiry_date, photo_path FROM ingredients WHERE id<>:id AND is_archived=0 AND quantity>0 AND lower(name)=lower(:name) AND category=:category AND unit=:unit ORDER BY id LIMIT 1");
    duplicate.bindValue(":id", item.id); duplicate.bindValue(":name", name); duplicate.bindValue(":category", category); duplicate.bindValue(":unit", unit);
    if (!duplicate.exec()) { db.rollback(); s_lastError = duplicate.lastError().text(); if (error) *error = s_lastError; return false; }

    if (duplicate.next()) {
        const int keepId = duplicate.value(0).toInt();
        const double totalQuantity = duplicate.value(1).toDouble() + item.quantity;
        const QDate existingExpiry = QDate::fromString(duplicate.value(2).toString(), Qt::ISODate);
        const QDate earliestExpiry = (!existingExpiry.isValid() || item.expiryDate < existingExpiry) ? item.expiryDate : existingExpiry; const QString photo = item.photoPath.isEmpty() ? duplicate.value(3).toString() : item.photoPath;
        QSqlQuery updateKeep(db); updateKeep.prepare("UPDATE ingredients SET quantity=:quantity, expiry_date=:expiry, photo_path=:photo_path WHERE id=:id");
        updateKeep.bindValue(":quantity", totalQuantity); updateKeep.bindValue(":expiry", earliestExpiry.toString(Qt::ISODate)); updateKeep.bindValue(":photo_path", photo); updateKeep.bindValue(":id", keepId);
        QSqlQuery moveRecords(db); moveRecords.prepare("UPDATE consumption_records SET ingredient_id=:keep WHERE ingredient_id=:old"); moveRecords.bindValue(":keep", keepId); moveRecords.bindValue(":old", item.id);
        QSqlQuery removeOld(db); removeOld.prepare("DELETE FROM ingredients WHERE id=:id"); removeOld.bindValue(":id", item.id);
        if (!updateKeep.exec() || !moveRecords.exec() || !removeOld.exec() || !db.commit()) {
            db.rollback(); s_lastError = db.lastError().text(); if (error) *error = s_lastError; return false;
        }
        return true;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE ingredients SET name=:name, category=:category, quantity=:quantity, unit=:unit, expiry_date=:expiry_date, photo_path=:photo_path WHERE id=:id");
    query.bindValue(":id", item.id); query.bindValue(":name", name); query.bindValue(":category", category);
    query.bindValue(":quantity", item.quantity); query.bindValue(":unit", unit); query.bindValue(":expiry_date", item.expiryDate.toString(Qt::ISODate)); query.bindValue(":photo_path", item.photoPath);
    if (query.exec() && query.numRowsAffected() > 0 && db.commit()) return true;
    db.rollback(); s_lastError = query.lastError().text().isEmpty() ? QStringLiteral("找不到要更新的食材") : query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::removeIngredient(int id, QString *error) {
    QSqlQuery query(database()); query.prepare("UPDATE ingredients SET is_archived=1 WHERE id=:id AND is_archived=0"); query.bindValue(":id", id);
    if (query.exec() && query.numRowsAffected() > 0) return true;
    s_lastError = query.lastError().text(); if (error) *error = s_lastError; return false;
}

bool DatabaseManager::restoreIngredient(int id, QString *error) {
    QSqlQuery query(database()); query.prepare("UPDATE ingredients SET is_archived=0 WHERE id=:id AND is_archived=1"); query.bindValue(":id", id);
    if (query.exec() && query.numRowsAffected() > 0) return true;
    s_lastError = query.lastError().text().isEmpty() ? QStringLiteral("找不到要恢复的食材") : query.lastError().text();
    if (error) *error = s_lastError;
    return false;
}

bool DatabaseManager::recordConsumption(int ingredientId, double quantity, const QString &type, QString *error) {
    if (!std::isfinite(quantity) || quantity <= 0 || (type != QStringLiteral("正常消耗") && type != QStringLiteral("丢弃"))) {
        if (error) *error = QStringLiteral("消耗数量或记录类型无效");
        return false;
    }
    QSqlDatabase db = database();
    if (!db.transaction()) { if (error) *error = db.lastError().text(); return false; }
    QSqlQuery find(db); find.prepare("SELECT name, unit, quantity, expiry_date FROM ingredients WHERE id=:id AND is_archived=0"); find.bindValue(":id", ingredientId);
    if (!find.exec() || !find.next()) { db.rollback(); if (error) *error = QStringLiteral("找不到对应食材"); return false; }
    const QString name = find.value(0).toString(); const QString unit = find.value(1).toString(); const double current = find.value(2).toDouble(); const QDate expiryDate = QDate::fromString(find.value(3).toString(), Qt::ISODate);
    if (quantity > current + 1e-9) { db.rollback(); if (error) *error = QStringLiteral("消耗数量不能大于库存数量"); return false; }
    QSqlQuery update(db); update.prepare("UPDATE ingredients SET quantity=CASE WHEN quantity-:quantity < 0.000000001 THEN 0 ELSE quantity-:quantity END WHERE id=:id"); update.bindValue(":quantity", quantity); update.bindValue(":id", ingredientId);
    QSqlQuery insert(db); insert.prepare("INSERT INTO consumption_records(ingredient_id, ingredient_name, quantity, unit, type, record_time) VALUES (:id,:name,:quantity,:unit,:type,:time)"); insert.bindValue(":id", ingredientId); insert.bindValue(":name", name); insert.bindValue(":quantity", quantity); insert.bindValue(":unit", unit); insert.bindValue(":type", type); insert.bindValue(":time", QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!update.exec() || !insert.exec()) { db.rollback(); s_lastError = db.lastError().text(); if (error) *error = s_lastError; return false; }
    const int recordId = insert.lastInsertId().toInt();
    const bool nearExpiry = expiryDate.isValid() && QDate::currentDate().daysTo(expiryDate) >= 0 && QDate::currentDate().daysTo(expiryDate) <= 3;
    bool rewardOk;
    if (type == QStringLiteral("丢弃")) rewardOk = addPointEvent(QStringLiteral("record:%1").arg(recordId), QStringLiteral("食材丢弃"), -5, QStringLiteral("丢弃 %1，建议下次提前安排使用").arg(name), error);
    else rewardOk = addPointEvent(QStringLiteral("record:%1").arg(recordId), nearExpiry ? QStringLiteral("临期救援") : QStringLiteral("正常消耗"), nearExpiry ? 5 : 3, nearExpiry ? QStringLiteral("及时使用临期食材：%1").arg(name) : QStringLiteral("完成一次食材消耗：%1").arg(name), error);
    if (!rewardOk) { db.rollback(); return false; }
    if (!db.commit()) { s_lastError = db.lastError().text(); if (error) *error = s_lastError; db.rollback(); return false; }
    return true;
}

bool DatabaseManager::recordRecipeConsumption(const QList<QPair<int, double>> &ingredients, QString *error, const QString &recipeName) {
    if (ingredients.isEmpty()) { if (error) *error = QStringLiteral("菜谱没有可扣减的食材"); return false; }
    QSqlDatabase db = database();
    if (!db.transaction()) { if (error) *error = db.lastError().text(); return false; }

    QMap<int, double> totals;
    for (const auto &entry : ingredients) {
        if (entry.first < 0 || !std::isfinite(entry.second) || entry.second <= 0) { db.rollback(); if (error) *error = QStringLiteral("菜谱用量无效"); return false; }
        totals[entry.first] += entry.second;
        if (!std::isfinite(totals[entry.first])) { db.rollback(); if (error) *error = QStringLiteral("菜谱用量超出范围"); return false; }
    }
    struct Stock { int id; QString name; QString unit; double quantity; };
    QList<Stock> stocks;
    for (auto it = totals.cbegin(); it != totals.cend(); ++it) {
        const QPair<int, double> entry(it.key(), it.value());
        if (entry.first < 0 || entry.second <= 0) { db.rollback(); if (error) *error = QStringLiteral("菜谱食材数据无效"); return false; }
        QSqlQuery find(db); find.prepare("SELECT name, unit, quantity, expiry_date FROM ingredients WHERE id=:id AND is_archived=0"); find.bindValue(":id", entry.first);
        if (!find.exec() || !find.next()) { db.rollback(); if (error) *error = QStringLiteral("库存已变化，请刷新后重试"); return false; }
        const QDate expiry = QDate::fromString(find.value(3).toString(), Qt::ISODate);
        if (!expiry.isValid() || expiry < QDate::currentDate()) { db.rollback(); if (error) *error = QStringLiteral("食材已过期或日期无效：%1").arg(find.value(0).toString()); return false; }
        if (find.value(2).toDouble() + 1e-9 < entry.second) { db.rollback(); if (error) *error = QStringLiteral("库存不足：%1").arg(find.value(0).toString()); return false; }
        stocks.append({entry.first, find.value(0).toString(), find.value(1).toString(), entry.second});
    }
    for (const auto &stock : stocks) {
        QSqlQuery update(db); update.prepare("UPDATE ingredients SET quantity=CASE WHEN quantity-:quantity < 0.000000001 THEN 0 ELSE quantity-:quantity END WHERE id=:id"); update.bindValue(":quantity", stock.quantity); update.bindValue(":id", stock.id);
        QSqlQuery insert(db); insert.prepare("INSERT INTO consumption_records(ingredient_id, ingredient_name, quantity, unit, type, record_time) VALUES(:id,:name,:quantity,:unit,'正常消耗',:time)");
        insert.bindValue(":id", stock.id); insert.bindValue(":name", stock.name); insert.bindValue(":quantity", stock.quantity); insert.bindValue(":unit", stock.unit); insert.bindValue(":time", QDateTime::currentDateTime().toString(Qt::ISODate));
        if (!update.exec() || !insert.exec()) { db.rollback(); s_lastError = db.lastError().text(); if (error) *error = s_lastError; return false; }
    }
    const QString key = QStringLiteral("recipe:%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!addPointEvent(key, QStringLiteral("完成烹饪"), 3, recipeName.isEmpty() ? QStringLiteral("完成一次菜谱烹饪") : QStringLiteral("完成菜谱：%1").arg(recipeName), error)) { db.rollback(); return false; }
    if (!recipeName.isEmpty()) {
        for (const auto &member : listFamilyPreferences()) {
            if (member.favoriteDishes.contains(recipeName, Qt::CaseInsensitive)
                && !addPointEvent(key + QStringLiteral(":family:%1").arg(member.id), QStringLiteral("家庭偏好"), 2, QStringLiteral("完成了 %1 喜欢的菜").arg(member.memberName), error)) { db.rollback(); return false; }
        }
    }
    if (db.commit()) return true;
    s_lastError = db.lastError().text(); if (error) *error = s_lastError; db.rollback(); return false;
}

QList<ConsumptionRecord> DatabaseManager::listConsumptionRecords(bool *ok) {
    if (ok) *ok = false;
    QList<ConsumptionRecord> result; QSqlQuery query(database());
    if (!query.exec("SELECT id, ingredient_id, ingredient_name, quantity, unit, type, record_time FROM consumption_records ORDER BY record_time DESC")) { s_lastError = query.lastError().text(); return result; }
    while (query.next()) { ConsumptionRecord item; item.id=query.value(0).toInt(); item.ingredientId=query.value(1).toInt(); item.ingredientName=query.value(2).toString(); item.quantity=query.value(3).toDouble(); item.unit=query.value(4).toString(); item.type=query.value(5).toString(); item.recordTime=QDateTime::fromString(query.value(6).toString(), Qt::ISODate); result.append(item); }
    if (query.lastError().isValid()) { s_lastError = query.lastError().text(); return {}; }
    if (ok) *ok = true;
    return result;
}

bool DatabaseManager::isRecipeFavorite(int recipeId) {
    QSqlQuery query(database()); query.prepare("SELECT COUNT(*) FROM favorite_recipes WHERE recipe_id=:id"); query.bindValue(":id", recipeId);
    return query.exec() && query.next() && query.value(0).toInt() > 0;
}

bool DatabaseManager::setRecipeFavorite(int recipeId, bool favorite) {
    QSqlQuery query(database());
    if (favorite) { query.prepare("INSERT OR IGNORE INTO favorite_recipes(recipe_id, created_at) VALUES (:id,:time)"); query.bindValue(":time", QDateTime::currentDateTime().toString(Qt::ISODate)); }
    else { query.prepare("DELETE FROM favorite_recipes WHERE recipe_id=:id"); }
    query.bindValue(":id", recipeId); if (query.exec()) return true; s_lastError = query.lastError().text(); return false;
}

int DatabaseManager::totalPoints() {
    QSqlQuery query(database());
    if (query.exec(QStringLiteral("SELECT total_points FROM user_points WHERE id=1")) && query.next()) return query.value(0).toInt();
    return 0;
}

int DatabaseManager::currentLevel() {
    QSqlQuery query(database());
    if (query.exec(QStringLiteral("SELECT level FROM user_points WHERE id=1")) && query.next()) return query.value(0).toInt();
    return 1;
}

int DatabaseManager::pointsToday() {
    QSqlQuery query(database());
    query.prepare(QStringLiteral("SELECT COALESCE(SUM(points),0) FROM point_events WHERE substr(created_at,1,10)=:day"));
    query.bindValue(QStringLiteral(":day"), QDate::currentDate().toString(Qt::ISODate));
    return query.exec() && query.next() ? query.value(0).toInt() : 0;
}

QList<PointEvent> DatabaseManager::listPointEvents(int limit) {
    QList<PointEvent> result;
    QSqlQuery query(database());
    query.prepare(QStringLiteral("SELECT id,event_key,event_type,points,description,created_at FROM point_events ORDER BY id DESC LIMIT :limit"));
    query.bindValue(QStringLiteral(":limit"), qMax(1, limit));
    if (!query.exec()) { s_lastError = query.lastError().text(); return result; }
    while (query.next()) {
        PointEvent event;
        event.id = query.value(0).toInt(); event.eventKey = query.value(1).toString(); event.eventType = query.value(2).toString();
        event.points = query.value(3).toInt(); event.description = query.value(4).toString(); event.createdAt = QDateTime::fromString(query.value(5).toString(), Qt::ISODate);
        result.append(event);
    }
    return result;
}

bool DatabaseManager::addPointEvent(const QString &eventKey, const QString &eventType, int points, const QString &description, QString *error) {
    if (eventKey.trimmed().isEmpty()) { if (error) *error = QStringLiteral("积分事件缺少唯一标识"); return false; }
    QSqlDatabase db = database();
    QSqlQuery boundary(db);
    if (!boundary.exec(QStringLiteral("SAVEPOINT point_event"))) { if (error) *error = boundary.lastError().text(); return false; }
    const auto rollback = [&boundary] { boundary.exec(QStringLiteral("ROLLBACK TO point_event")); boundary.exec(QStringLiteral("RELEASE point_event")); };
    QSqlQuery insert(db);
    insert.prepare(QStringLiteral("INSERT OR IGNORE INTO point_events(event_key,event_type,points,description,created_at) VALUES(:key,:type,:points,:description,:time)"));
    insert.bindValue(QStringLiteral(":key"), eventKey); insert.bindValue(QStringLiteral(":type"), eventType); insert.bindValue(QStringLiteral(":points"), points); insert.bindValue(QStringLiteral(":description"), description); insert.bindValue(QStringLiteral(":time"), QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!insert.exec()) { rollback(); s_lastError = insert.lastError().text(); if (error) *error = s_lastError; return false; }
    if (insert.numRowsAffected() == 0) { const bool ok = boundary.exec(QStringLiteral("RELEASE point_event")); if (!ok) { if (error) *error = boundary.lastError().text(); rollback(); } return ok; }
    QSqlQuery current(db);
    if (!current.exec(QStringLiteral("SELECT total_points FROM user_points WHERE id=1")) || !current.next()) { rollback(); s_lastError = current.lastError().text(); if (error) *error = s_lastError; return false; }
    const int total = qMax(0, current.value(0).toInt() + points);
    QSqlQuery update(db); update.prepare(QStringLiteral("UPDATE user_points SET total_points=:points, level=:level WHERE id=1")); update.bindValue(QStringLiteral(":points"), total); update.bindValue(QStringLiteral(":level"), 1 + total / 100);
    if (!update.exec() || !boundary.exec(QStringLiteral("RELEASE point_event"))) { rollback(); s_lastError = update.lastError().text(); if (error) *error = s_lastError; return false; }
    return true;
}

bool DatabaseManager::settleDailyBonus(QString *error) {
    const auto items = listIngredients();
    if (items.isEmpty()) return true;
    const QDate today = QDate::currentDate();
    for (const auto &item : items) if (item.quantity > 0 && item.expiryDate.isValid() && item.expiryDate < today) return true;
    const QString day = today.toString(Qt::ISODate);
    return addPointEvent(QStringLiteral("daily-health:%1").arg(day), QStringLiteral("库存健康"), 3, QStringLiteral("今天没有食材过期，厨房状态良好"), error);
}

QList<FamilyPreference> DatabaseManager::listFamilyPreferences() {
    QList<FamilyPreference> result; QSqlQuery query(database());
    if (!query.exec("SELECT id, member_name, favorite_dishes, taste, allergies, dislikes, notes FROM family_preferences ORDER BY id ASC")) { s_lastError=query.lastError().text(); return result; }
    while(query.next()){ FamilyPreference item; item.id=query.value(0).toInt(); item.memberName=query.value(1).toString(); item.favoriteDishes=query.value(2).toString(); item.taste=query.value(3).toString(); item.allergies=query.value(4).toString(); item.dislikes=query.value(5).toString(); item.notes=query.value(6).toString(); result.append(item); }
    return result;
}

bool DatabaseManager::saveFamilyPreference(const FamilyPreference &item, QString *error) {
    if (item.memberName.trimmed().isEmpty()) { if (error) *error = QStringLiteral("请输入家人名字"); return false; }
    QSqlQuery duplicate(database());
    duplicate.prepare("SELECT id FROM family_preferences WHERE lower(member_name)=lower(:name) AND id<>:id LIMIT 1");
    duplicate.bindValue(":name", item.memberName.trimmed()); duplicate.bindValue(":id", item.id);
    if (!duplicate.exec()) { s_lastError = duplicate.lastError().text(); if (error) *error = s_lastError; return false; }
    if (duplicate.next()) { const QString message = QStringLiteral("该家人已存在，请直接编辑原有资料"); s_lastError = message; if (error) *error = message; return false; }
    QSqlQuery query(database());
    if (item.id < 0) { query.prepare("INSERT INTO family_preferences(member_name,favorite_dishes,taste,allergies,dislikes,notes,updated_at) VALUES(:name,:favorites,:taste,:allergies,:dislikes,:notes,:time)"); }
    else { query.prepare("UPDATE family_preferences SET member_name=:name,favorite_dishes=:favorites,taste=:taste,allergies=:allergies,dislikes=:dislikes,notes=:notes,updated_at=:time WHERE id=:id"); query.bindValue(":id",item.id); }
    query.bindValue(":name",item.memberName.trimmed()); query.bindValue(":favorites",item.favoriteDishes.trimmed()); query.bindValue(":taste",item.taste.trimmed()); query.bindValue(":allergies",item.allergies.trimmed()); query.bindValue(":dislikes",item.dislikes.trimmed()); query.bindValue(":notes",item.notes.trimmed()); query.bindValue(":time",QDateTime::currentDateTime().toString(Qt::ISODate));
    if (query.exec()) return true;
    s_lastError = query.lastError().text();
    if (error) *error = s_lastError;
    return false;
}

bool DatabaseManager::removeFamilyPreference(int id, QString *error) { QSqlQuery query(database()); query.prepare("DELETE FROM family_preferences WHERE id=:id"); query.bindValue(":id",id); if(query.exec())return true; s_lastError=query.lastError().text(); if(error)*error=s_lastError; return false; }

QStringList DatabaseManager::listMenuDishes() { QStringList result; QSqlQuery query(database()); if(!query.exec("SELECT dish_name FROM daily_menu WHERE enabled=1 ORDER BY id ASC")){s_lastError=query.lastError().text();return result;} while(query.next())result<<query.value(0).toString(); return result; }
bool DatabaseManager::saveMenuDishes(const QStringList &dishes, QString *error) { QSqlDatabase db=database(); if(!db.transaction()){if(error)*error=db.lastError().text();return false;} QSqlQuery clear(db); if(!clear.exec("DELETE FROM daily_menu")){db.rollback();if(error)*error=clear.lastError().text();return false;} QSqlQuery insert(db); insert.prepare("INSERT INTO daily_menu(dish_name,enabled,updated_at) VALUES(:dish,1,:time)"); for(const auto &dish:dishes){insert.bindValue(":dish",dish);insert.bindValue(":time",QDateTime::currentDateTime().toString(Qt::ISODate));if(!insert.exec()){db.rollback();if(error)*error=insert.lastError().text();return false;}} if(!db.commit()){if(error)*error=db.lastError().text();return false;} return true; }
QList<FamilyOrder> DatabaseManager::listFamilyOrders() { QList<FamilyOrder> result; QSqlQuery query(database()); if(!query.exec("SELECT id,member_name,dish_name,status,ordered_at FROM family_orders ORDER BY ordered_at DESC")){s_lastError=query.lastError().text();return result;} while(query.next()){FamilyOrder item;item.id=query.value(0).toInt();item.memberName=query.value(1).toString();item.dishName=query.value(2).toString();item.status=query.value(3).toString();item.orderedAt=QDateTime::fromString(query.value(4).toString(),Qt::ISODate);result.append(item);}return result; }
bool DatabaseManager::addFamilyOrder(const QString &memberName, const QString &dishName, QString *error) { QSqlQuery query(database()); query.prepare("INSERT INTO family_orders(member_name,dish_name,status,ordered_at) VALUES(:member,:dish,'待制作',:time)");query.bindValue(":member",memberName);query.bindValue(":dish",dishName);query.bindValue(":time",QDateTime::currentDateTime().toString(Qt::ISODate));if(query.exec())return true;s_lastError=query.lastError().text();if(error)*error=s_lastError;return false; }
bool DatabaseManager::updateFamilyOrderStatus(int id, const QString &status, QString *error) {
    QSqlDatabase db = database();
    if (!db.transaction()) { if (error) *error = db.lastError().text(); return false; }
    QSqlQuery current(db);
    current.prepare(QStringLiteral("SELECT status FROM family_orders WHERE id=:id")); current.bindValue(":id", id);
    if (!current.exec() || !current.next()) { db.rollback(); if (error) *error = QStringLiteral("找不到订单，请刷新后重试"); return false; }
    const QString previous = current.value(0).toString();
    current.finish();
    if (previous == status) { db.rollback(); return true; }
    const bool allowed = (previous == QStringLiteral("待制作") && status == QStringLiteral("制作中"))
        || (previous == QStringLiteral("制作中") && status == QStringLiteral("已完成"));
    if (!allowed) { db.rollback(); if (error) *error = QStringLiteral("订单需按待制作、制作中、已完成的顺序更新；已完成订单不能回退。"); return false; }
    QSqlQuery update(db);
    update.prepare(QStringLiteral("UPDATE family_orders SET status=:status WHERE id=:id AND status=:previous"));
    update.bindValue(":status", status); update.bindValue(":id", id); update.bindValue(":previous", previous);
    if (!update.exec() || update.numRowsAffected() != 1) { db.rollback(); if (error) *error = QStringLiteral("订单状态已变化，请刷新后重试"); return false; }
    if (status == QStringLiteral("已完成") && !addPointEvent(QStringLiteral("order:%1:done").arg(id), QStringLiteral("家庭协作"), 2, QStringLiteral("完成一笔家人点餐"), error)) { db.rollback(); return false; }
    if (!db.commit()) { s_lastError = db.lastError().text(); db.rollback(); if (error) *error = s_lastError; return false; }
    return true;
}

bool DatabaseManager::createTables() {
    QSqlDatabase db = database();
    QSqlQuery check(db);
    if (!check.exec(QStringLiteral("PRAGMA quick_check")) || !check.next() || check.value(0).toString() != QStringLiteral("ok")) {
        s_lastError = QStringLiteral("数据库完整性检查失败，请保留原数据库并从备份恢复。");
        return false;
    }
    check.finish();
    if (!check.exec(QStringLiteral("PRAGMA user_version")) || !check.next()) { s_lastError = check.lastError().text(); return false; }
    const int version = check.value(0).toInt();
    check.finish();
    if (version > 3) { s_lastError = QStringLiteral("数据库由更新版本创建，请使用更新版本的程序打开。"); return false; }
    if (version < 2) {
        // VACUUM INTO creates a consistent snapshot, including committed WAL data.
        const QString backupDir = QFileInfo(s_databasePath).absolutePath() + QStringLiteral("/backups");
        if (!QDir().mkpath(backupDir)) { s_lastError = QStringLiteral("无法创建升级前备份目录，已取消升级。"); return false; }
        QString backupPath = backupDir + QStringLiteral("/before_v2_%1.db").arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd_hhmmsszzz")));
        backupPath.replace(QLatin1Char('\''), QStringLiteral("''"));
        if (!check.exec(QStringLiteral("VACUUM INTO '%1'").arg(backupPath))) { s_lastError = QStringLiteral("升级前备份失败：%1").arg(check.lastError().text()); return false; }
        check.finish();
        if (!db.transaction()) { s_lastError = db.lastError().text(); return false; }
        if (!createTablesInternal()) { db.rollback(); return false; }
        // Rebuild the historical table so old CASCADE foreign keys are actually migrated.
        // Unlinked historical snapshots remain readable with a NULL inventory reference.
        const QStringList migration = {
            QStringLiteral("CREATE TABLE consumption_records_v2 (id INTEGER PRIMARY KEY AUTOINCREMENT, ingredient_id INTEGER, ingredient_name TEXT NOT NULL, quantity REAL NOT NULL CHECK(quantity>0), unit TEXT NOT NULL, type TEXT NOT NULL CHECK(type IN ('正常消耗','丢弃')), record_time TEXT NOT NULL, FOREIGN KEY(ingredient_id) REFERENCES ingredients(id) ON DELETE RESTRICT)"),
            QStringLiteral("INSERT INTO consumption_records_v2 SELECT r.id, i.id, r.ingredient_name, r.quantity, r.unit, r.type, r.record_time FROM consumption_records r LEFT JOIN ingredients i ON i.id=r.ingredient_id"),
            QStringLiteral("DROP TABLE consumption_records"),
            QStringLiteral("ALTER TABLE consumption_records_v2 RENAME TO consumption_records"),
            QStringLiteral("PRAGMA user_version=2")
        };
        for (const QString &sql : migration) if (!check.exec(sql)) { s_lastError = check.lastError().text(); db.rollback(); return false; }
        check.finish();
        if (!check.exec(QStringLiteral("PRAGMA foreign_key_check")) || check.next()) { s_lastError = QStringLiteral("数据库外键检查失败，升级已回滚，请保留备份。"); check.finish(); db.rollback(); return false; }
        check.finish();
        if (!db.commit()) { s_lastError = db.lastError().text(); db.rollback(); return false; }
    }
    if (version < 3) {
        const QString dir = QFileInfo(s_databasePath).absolutePath() + QStringLiteral("/backups");
        if (!QDir().mkpath(dir)) { s_lastError = QStringLiteral("无法创建升级备份目录"); return false; }
        QString path = dir + QStringLiteral("/before_v3_%1.db").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        path.replace(QLatin1Char('\''), QStringLiteral("''"));
        if (!check.exec(QStringLiteral("VACUUM INTO '%1'").arg(path))) { s_lastError = check.lastError().text(); return false; }
        check.finish();
        if (!db.transaction()) { s_lastError = db.lastError().text(); return false; }
        const QStringList sql = {
            QStringLiteral("CREATE TABLE shopping_items(id INTEGER PRIMARY KEY AUTOINCREMENT,name TEXT NOT NULL,quantity REAL NOT NULL CHECK(quantity>0),unit TEXT NOT NULL,source TEXT NOT NULL DEFAULT '',is_purchased INTEGER NOT NULL DEFAULT 0,is_stocked INTEGER NOT NULL DEFAULT 0)"),
            QStringLiteral("CREATE TABLE meal_plan_history(id INTEGER PRIMARY KEY AUTOINCREMENT,days INTEGER NOT NULL CHECK(days IN (1,3,7)),content TEXT NOT NULL,created_at TEXT NOT NULL)"),
            QStringLiteral("PRAGMA user_version=3")
        };
        for (const auto &statement : sql) if (!check.exec(statement)) { s_lastError = check.lastError().text(); db.rollback(); return false; }
        check.finish();
        if (!db.commit()) { s_lastError = db.lastError().text(); db.rollback(); return false; }
    }
    return addPointEvent(QStringLiteral("welcome:initial-energy"), QStringLiteral("初始体验能量"), 20, QStringLiteral("欢迎使用食光里，赠送 20 点体验能量"));
}

bool DatabaseManager::createTablesInternal() {
    const QStringList statements = {
        "CREATE TABLE IF NOT EXISTS ingredients ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "name TEXT NOT NULL, category TEXT NOT NULL, "
        "quantity REAL NOT NULL CHECK(quantity >= 0), is_archived INTEGER NOT NULL DEFAULT 0, "
        "unit TEXT NOT NULL, expiry_date TEXT NOT NULL, photo_path TEXT)",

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
        "FOREIGN KEY(ingredient_id) REFERENCES ingredients(id) ON DELETE RESTRICT)",

        "CREATE TABLE IF NOT EXISTS favorite_recipes ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, recipe_id INTEGER NOT NULL UNIQUE, "
        "created_at TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS family_preferences ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, member_name TEXT NOT NULL, "
        "favorite_dishes TEXT, taste TEXT, allergies TEXT, dislikes TEXT, notes TEXT, updated_at TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS daily_menu ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, dish_name TEXT NOT NULL UNIQUE, enabled INTEGER NOT NULL DEFAULT 1, updated_at TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS family_orders ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, member_name TEXT NOT NULL, dish_name TEXT NOT NULL, "
        "status TEXT NOT NULL, ordered_at TEXT NOT NULL)",

        "CREATE TABLE IF NOT EXISTS user_points ("
        "id INTEGER PRIMARY KEY CHECK(id=1), total_points INTEGER NOT NULL DEFAULT 0, level INTEGER NOT NULL DEFAULT 1)",

        "CREATE TABLE IF NOT EXISTS point_events ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, event_key TEXT NOT NULL UNIQUE, event_type TEXT NOT NULL, "
        "points INTEGER NOT NULL, description TEXT NOT NULL, created_at TEXT NOT NULL)"
    };

    QSqlQuery query(database());
    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            s_lastError = query.lastError().text();
            return false;
        }
    }
    QSqlQuery pointsInit(database());
    if (!pointsInit.exec(QStringLiteral("INSERT OR IGNORE INTO user_points(id,total_points,level) VALUES(1,0,1)"))) { s_lastError = pointsInit.lastError().text(); return false; }
    QSqlQuery columnQuery(database());
    bool hasPhotoPath = false;
    if (!columnQuery.exec("PRAGMA table_info(ingredients)")) { s_lastError = columnQuery.lastError().text(); return false; }
    while (columnQuery.next()) if (columnQuery.value(1).toString() == QStringLiteral("photo_path")) { hasPhotoPath = true; break; }
    if (!hasPhotoPath && !columnQuery.exec("ALTER TABLE ingredients ADD COLUMN photo_path TEXT")) { s_lastError = columnQuery.lastError().text(); return false; }
    bool hasArchived = false;
    QSqlQuery archivedColumns(database());
    if (!archivedColumns.exec("PRAGMA table_info(ingredients)")) { s_lastError = archivedColumns.lastError().text(); return false; }
    while (archivedColumns.next()) if (archivedColumns.value(1).toString() == QStringLiteral("is_archived")) { hasArchived = true; break; }
    if (!hasArchived && !archivedColumns.exec("ALTER TABLE ingredients ADD COLUMN is_archived INTEGER NOT NULL DEFAULT 0")) { s_lastError = archivedColumns.lastError().text(); return false; }
    QSqlQuery menuQuery(database());
    if (!menuQuery.exec("SELECT COUNT(*) FROM daily_menu") || !menuQuery.next()) { s_lastError=menuQuery.lastError().text(); return false; }
    if (menuQuery.value(0).toInt() == 0) {
        const QStringList defaults = {QStringLiteral("西红柿炒鸡蛋"),QStringLiteral("蔬菜沙拉"),QStringLiteral("土豆牛肉"),QStringLiteral("番茄鸡蛋面"),QStringLiteral("鸡蛋羹"),QStringLiteral("青椒肉丝")};
        QSqlQuery insert(database()); insert.prepare("INSERT OR IGNORE INTO daily_menu(dish_name,enabled,updated_at) VALUES(:dish,1,:time)");
        for (const auto &dish : defaults) { insert.bindValue(":dish",dish); insert.bindValue(":time",QDateTime::currentDateTime().toString(Qt::ISODate)); if(!insert.exec()){s_lastError=insert.lastError().text();return false;} }
    }
    // Do not rewrite historical names or merge inventory on every launch.
    return true;
}

bool DatabaseManager::normalizeIngredients() {
    QSqlDatabase db = database();
    if (!db.transaction()) { s_lastError = db.lastError().text(); return false; }
    QSqlQuery query(db);
    if (!query.exec("SELECT id, name, category, quantity, unit, expiry_date, photo_path FROM ingredients WHERE is_archived=0 ORDER BY id ASC")) { db.rollback(); s_lastError=query.lastError().text(); return false; }
    struct Existing { int id; double quantity; QDate expiry; QString photoPath; };
    QHash<QString, Existing> seen;
    while (query.next()) {
        const int id=query.value(0).toInt(); const QString name=query.value(1).toString(); const QString category=query.value(2).toString(); const QString unit=query.value(4).toString(); const QString key=canonicalIngredientName(name).toLower()+QStringLiteral("\u001f")+category+QStringLiteral("\u001f")+unit; const double quantity=query.value(3).toDouble(); const QDate expiry=QDate::fromString(query.value(5).toString(),Qt::ISODate); const QString photoPath=query.value(6).toString();
        if (quantity <= 0) continue;
        if (!seen.contains(key)) { seen.insert(key, {id, quantity, expiry, photoPath}); continue; }
        Existing current=seen.value(key); const QDate earliest=(!current.expiry.isValid() || (expiry.isValid() && expiry<current.expiry))?expiry:current.expiry; const QString mergedPhoto = current.photoPath.isEmpty() ? photoPath : current.photoPath;
        QSqlQuery move(db); move.prepare("UPDATE consumption_records SET ingredient_id=:keep WHERE ingredient_id=:duplicate"); move.bindValue(":keep",current.id); move.bindValue(":duplicate",id); if(!move.exec()){db.rollback();s_lastError=move.lastError().text();return false;}
        QSqlQuery remove(db); remove.prepare("DELETE FROM ingredients WHERE id=:id"); remove.bindValue(":id",id); if(!remove.exec()){db.rollback();s_lastError=remove.lastError().text();return false;}
        QSqlQuery update(db); update.prepare("UPDATE ingredients SET quantity=:quantity, expiry_date=:expiry_date, photo_path=:photo_path WHERE id=:id"); update.bindValue(":quantity",current.quantity+quantity); update.bindValue(":expiry_date",earliest.toString(Qt::ISODate)); update.bindValue(":photo_path",mergedPhoto); update.bindValue(":id",current.id); if(!update.exec()){db.rollback();s_lastError=update.lastError().text();return false;}
        current.quantity += quantity; current.expiry=earliest; current.photoPath=mergedPhoto; seen.insert(key,current);
    }
    if (!db.commit()) { s_lastError=db.lastError().text(); db.rollback(); return false; }
    return true;
}

QList<ShoppingItem> DatabaseManager::listShoppingItems(QString *error) {
    if (error) error->clear();
    QList<ShoppingItem> result; QSqlQuery q(database());
    if (!q.exec("SELECT id,name,quantity,unit,source,is_purchased,is_stocked FROM shopping_items ORDER BY is_stocked,is_purchased,id DESC")) { if (error) *error=q.lastError().text(); return {}; }
    while(q.next()) { ShoppingItem i; i.id=q.value(0).toInt(); i.name=q.value(1).toString(); i.quantity=q.value(2).toDouble(); i.unit=q.value(3).toString(); i.source=q.value(4).toString(); i.purchased=q.value(5).toBool(); i.stocked=q.value(6).toBool(); result<<i; }
    if(q.lastError().isValid()) { if(error)*error=q.lastError().text(); return {}; } return result;
}

bool DatabaseManager::saveShoppingItem(const ShoppingItem &item, QString *error) {
    if(error) error->clear();
    if(item.name.trimmed().isEmpty() || item.unit.trimmed().isEmpty() || !std::isfinite(item.quantity) || item.quantity<=0) { if(error)*error=QStringLiteral("请填写名称、有效数量和单位"); return false; }
    QSqlDatabase db=database(); if(!db.transaction()){if(error)*error=db.lastError().text();return false;}
    QSqlQuery q(db); int id=item.id;
    if(id<0) {
        q.prepare("SELECT id FROM shopping_items WHERE name=:name AND unit=:unit AND is_purchased=0 AND is_stocked=0 LIMIT 1");
        q.bindValue(":name",canonicalIngredientName(item.name));q.bindValue(":unit",item.unit.trimmed());
        if(!q.exec()){if(error)*error=q.lastError().text();db.rollback();return false;}
        if(q.next()) id=q.value(0).toInt(); q.finish();
    }
    if(item.id<0 && id>=0) q.prepare("UPDATE shopping_items SET quantity=MAX(quantity,:quantity) WHERE id=:id AND is_stocked=0");
    else if(id>=0) q.prepare("UPDATE shopping_items SET name=:name,quantity=:quantity,unit=:unit,source=:source,is_purchased=:purchased WHERE id=:id AND is_stocked=0");
    else q.prepare("INSERT INTO shopping_items(name,quantity,unit,source,is_purchased) VALUES(:name,:quantity,:unit,:source,:purchased)");
    if(id>=0)q.bindValue(":id",id);
    if(!(item.id<0 && id>=0)){q.bindValue(":name",canonicalIngredientName(item.name));q.bindValue(":unit",item.unit.trimmed());q.bindValue(":source",item.source.isEmpty()?QStringLiteral("手动添加"):item.source);q.bindValue(":purchased",item.purchased?1:0);}
    q.bindValue(":quantity",item.quantity);
    if(!q.exec() || q.numRowsAffected()!=1){if(error)*error=q.lastError().text().isEmpty()?QStringLiteral("记录已入库或不存在，不能修改"):q.lastError().text();db.rollback();return false;}
    if(!db.commit()){if(error)*error=db.lastError().text();db.rollback();return false;}return true;
}

bool DatabaseManager::removeShoppingItem(int id, QString *error) {
    QSqlQuery q(database());q.prepare("DELETE FROM shopping_items WHERE id=:id");q.bindValue(":id",id);
    if(q.exec() && q.numRowsAffected()==1)return true;
    if(error)*error=q.lastError().text().isEmpty()?QStringLiteral("记录不存在"):q.lastError().text();return false;
}

bool DatabaseManager::stockShoppingItem(int id,const QString &category,const QDate &expiry,QString *error) {
    if(category.trimmed().isEmpty() || !expiry.isValid() || expiry<QDate::currentDate()){if(error)*error=QStringLiteral("请填写分类和未过期的到期日期");return false;}
    QSqlDatabase db=database();if(!db.transaction()){if(error)*error=db.lastError().text();return false;}
    QSqlQuery q(db);q.prepare("SELECT name,quantity,unit FROM shopping_items WHERE id=:id AND is_stocked=0");q.bindValue(":id",id);
    if(!q.exec()||!q.next()){if(error)*error=QStringLiteral("记录已入库或不存在");db.rollback();return false;}
    const QString name=q.value(0).toString(),unit=q.value(2).toString();const double quantity=q.value(1).toDouble();q.finish();
    q.prepare("SELECT id,quantity,expiry_date FROM ingredients WHERE name=:name AND category=:category AND unit=:unit AND quantity>0 AND is_archived=0 ORDER BY id LIMIT 1");
    q.bindValue(":name",name);q.bindValue(":category",category.trimmed());q.bindValue(":unit",unit);
    if(!q.exec()){if(error)*error=q.lastError().text();db.rollback();return false;}
    int keep=-1;double total=quantity;QDate date=expiry;
    if(q.next()){keep=q.value(0).toInt();total+=q.value(1).toDouble();const QDate old=QDate::fromString(q.value(2).toString(),Qt::ISODate);if(old.isValid()&&old<date)date=old;}q.finish();
    if(keep>=0){q.prepare("UPDATE ingredients SET quantity=:quantity,expiry_date=:expiry WHERE id=:id");q.bindValue(":id",keep);}
    else {q.prepare("INSERT INTO ingredients(name,category,quantity,unit,expiry_date,is_archived) VALUES(:name,:category,:quantity,:unit,:expiry,0)");q.bindValue(":name",name);q.bindValue(":category",category.trimmed());q.bindValue(":unit",unit);}
    q.bindValue(":quantity",total);q.bindValue(":expiry",date.toString(Qt::ISODate));
    if(!q.exec()){if(error)*error=q.lastError().text();db.rollback();return false;}
    q.prepare("UPDATE shopping_items SET is_purchased=1,is_stocked=1 WHERE id=:id AND is_stocked=0");q.bindValue(":id",id);
    if(!q.exec()||q.numRowsAffected()!=1){if(error)*error=QStringLiteral("入库状态已变化");db.rollback();return false;}
    if(!db.commit()){if(error)*error=db.lastError().text();db.rollback();return false;}return true;
}

bool DatabaseManager::saveMealPlan(int days,const QString &text,QString *error) {
    if((days!=1&&days!=3&&days!=7)||text.trimmed().isEmpty()){if(error)*error=QStringLiteral("计划内容无效");return false;}
    QSqlQuery q(database());q.prepare("INSERT INTO meal_plan_history(days,content,created_at) VALUES(:days,:text,:time)");q.bindValue(":days",days);q.bindValue(":text",text);q.bindValue(":time",QDateTime::currentDateTime().toString(Qt::ISODate));
    if(q.exec())return true;if(error)*error=q.lastError().text();return false;
}
QString DatabaseManager::latestMealPlan(int *days) {
    QSqlQuery q(database());if(q.exec("SELECT days,content FROM meal_plan_history ORDER BY id DESC LIMIT 1")&&q.next()){if(days)*days=q.value(0).toInt();return q.value(1).toString();}return {};
}
