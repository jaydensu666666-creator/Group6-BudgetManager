#ifndef CATEGORY_REPOSITORY_H
#define CATEGORY_REPOSITORY_H

#include <optional>
#include <vector>

#include <QMap>
#include <QString>

#include "Category.h"

class Database;
class QSqlQuery;

class CategoryRepository {
public:
    explicit CategoryRepository(Database& database) : database(database) {}

    std::optional<std::vector<Category>> categories();
    std::optional<int> insertCategory(const QString& name);
    bool renameCategory(int categoryId, const QString& name);
    bool deleteCategory(int categoryId);
    std::optional<QMap<int, double>> limits(int budgetId);
    bool setLimit(int budgetId, int categoryId, double amount);
    bool removeLimit(int budgetId, int categoryId);
    QString lastError() const { return error; }

private:
    Database& database;
    QString error;

    bool run(QSqlQuery& query);
};

#endif
