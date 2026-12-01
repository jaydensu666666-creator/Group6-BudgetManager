#include "CategoryRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "Database.h"

bool CategoryRepository::run(QSqlQuery& query) {
    if (query.exec()) {
        return true;
    }
    error = query.lastError().text();
    return false;
}

std::optional<std::vector<Category>> CategoryRepository::categories() {
    QSqlQuery query(database.connection());
    query.prepare("SELECT category_id, name FROM category ORDER BY name = 'Uncategorized', category_id");
    if (!run(query)) {
        return std::nullopt;
    }
    std::vector<Category> categories;
    while (query.next()) {
        categories.push_back({query.value(0).toInt(), query.value(1).toString()});
    }
    return categories;
}

std::optional<int> CategoryRepository::insertCategory(const QString& name) {
    QSqlQuery query(database.connection());
    query.prepare("INSERT INTO category (name) SELECT ? WHERE NOT EXISTS"
                  " (SELECT 1 FROM category WHERE name = ? COLLATE NOCASE)");
    query.addBindValue(name);
    query.addBindValue(name);
    if (!run(query)) return std::nullopt;
    if (query.numRowsAffected() != 1) {
        error = "That category name is already in use.";
        return std::nullopt;
    }
    return query.lastInsertId().toInt();
}

bool CategoryRepository::renameCategory(int categoryId, const QString& name) {
    QSqlQuery query(database.connection());
    query.prepare("UPDATE category SET name = ? WHERE category_id = ? AND NOT EXISTS"
                  " (SELECT 1 FROM category WHERE name = ? COLLATE NOCASE AND category_id <> ?)");
    query.addBindValue(name);
    query.addBindValue(categoryId);
    query.addBindValue(name);
    query.addBindValue(categoryId);
    if (!run(query)) return false;
    if (query.numRowsAffected() != 1) {
        error = "That category is unavailable or the name is already in use.";
        return false;
    }
    return true;
}

bool CategoryRepository::deleteCategory(int categoryId) {
    auto db = database.connection();
    if (!db.transaction()) {
        error = db.lastError().text();
        return false;
    }
    QSqlQuery query(db);
    for (const auto* sql : {"UPDATE expense SET category_id = NULL WHERE category_id = ?",
                            "DELETE FROM budget_category WHERE category_id = ?",
                            "DELETE FROM category WHERE category_id = ?"}) {
        query.prepare(sql);
        query.addBindValue(categoryId);
        if (!run(query)) {
            db.rollback();
            return false;
        }
    }
    if (db.commit()) return true;
    error = db.lastError().text();
    db.rollback();
    return false;
}

std::optional<QMap<int, double>> CategoryRepository::limits(int budgetId) {
    QSqlQuery query(database.connection());
    query.prepare("SELECT category_id, limit_amount FROM budget_category WHERE budget_id = ?");
    query.addBindValue(budgetId);
    if (!run(query)) {
        return std::nullopt;
    }
    QMap<int, double> limits;
    while (query.next()) {
        limits.insert(query.value(0).toInt(), query.value(1).toDouble());
    }
    return limits;
}

bool CategoryRepository::setLimit(int budgetId, int categoryId, double amount) {
    QSqlQuery query(database.connection());
    query.prepare("INSERT INTO budget_category (budget_id, category_id, limit_amount) VALUES (?, ?, ?)"
                  " ON CONFLICT (budget_id, category_id) DO UPDATE SET limit_amount = excluded.limit_amount");
    query.addBindValue(budgetId);
    query.addBindValue(categoryId);
    query.addBindValue(amount);
    return run(query);
}

bool CategoryRepository::removeLimit(int budgetId, int categoryId) {
    QSqlQuery query(database.connection());
    query.prepare("DELETE FROM budget_category WHERE budget_id = ? AND category_id = ?");
    query.addBindValue(budgetId);
    query.addBindValue(categoryId);
    return run(query);
}
