#ifndef SAVINGS_REPOSITORY_H
#define SAVINGS_REPOSITORY_H
#include "Budget.h"
class BudgetRepository;
// Author: Zhaorong Chen. Only repository classes execute SQL.
class SavingsRepository {
public:
    explicit SavingsRepository(BudgetRepository& repository);
    bool initialize();
    bool save(const Budget& budget, bool ownTransaction = true);
    bool load(Budget& budget);
    QString lastError() const { return error; }
private:
    QString connection;
    QString error;
    bool execute(const QString& sql);
};
#endif
