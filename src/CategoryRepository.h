#ifndef CATEGORY_REPOSITORY_H
#define CATEGORY_REPOSITORY_H

#include <optional>
#include <vector>

#include <QMap>
#include <QString>

class Database;
class QSqlQuery;

struct Category {
    int id;
    QString name;
};

class CategoryRepository {
public:
    explicit CategoryRepository(Database& database) : database(database) {}

    std::optional<std::vector<Category>> categories();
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
