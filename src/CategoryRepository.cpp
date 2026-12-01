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
