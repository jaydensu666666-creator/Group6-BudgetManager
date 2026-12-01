#include "SavingsRepository.h"
#include "BudgetRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
SavingsRepository::SavingsRepository(BudgetRepository& repository)
    : connection(repository.databaseConnection()) {}
bool SavingsRepository::execute(const QString& sql) {
    QSqlQuery q(QSqlDatabase::database(connection));
    if (q.exec(sql)) return true;
    error = q.lastError().text(); return false;
}
bool SavingsRepository::initialize() { return QSqlDatabase::database(connection).isOpen(); }
bool SavingsRepository::save(const Budget& budget, bool ownTransaction) {
    auto db = QSqlDatabase::database(connection);
    if (budget.getBudgetId() <= 0) { error = "Save the term first."; return false; }
    if (ownTransaction && !db.transaction()) { error = db.lastError().text(); return false; }
    auto run = [&](QSqlQuery& q) { if (q.exec()) return true; error = q.lastError().text(); return false; };
    bool ok = true;
    QSqlQuery q(db);
    for (const auto& income : budget.getIncomes()) {
        q.prepare("INSERT INTO income (income_id,budget_id,amount,date,source,to_savings) VALUES (?,?,?,?,?,?) ON CONFLICT(income_id) DO NOTHING");
        q.addBindValue(income.id); q.addBindValue(income.termKey.toInt()); q.addBindValue(income.amount);
        q.addBindValue(income.date.toString(Qt::ISODate)); q.addBindValue(income.description); q.addBindValue(income.saved);
        if (!run(q)) { ok = false; break; }
    }
    if (ok) {
        q.prepare("INSERT INTO savings_goal (goal_id,name,target_amount) VALUES (1,'Savings goal',?) ON CONFLICT(goal_id) DO UPDATE SET target_amount=excluded.target_amount");
        q.addBindValue(budget.goal.target); ok = run(q);
    }
    if (!ownTransaction) return ok;
    if (ok && db.commit()) return true;
    if (ok) error = db.lastError().text();
    db.rollback(); return false;
}
bool SavingsRepository::load(Budget& budget) {
    QSqlQuery q(QSqlDatabase::database(connection));
    q.prepare("SELECT COALESCE(SUM(savings_amount),0) FROM budget WHERE budget_id <> ?");
    q.addBindValue(budget.getBudgetId());
    if (!q.exec() || !q.next()) { error=q.lastError().text(); return false; }
    budget.setPastSavings(q.value(0).toDouble());
    if (!q.exec("SELECT income_id,amount,date,source,to_savings,budget_id FROM income ORDER BY income_id")) { error=q.lastError().text(); return false; }
    while (q.next()) budget.loadIncome({q.value(0).toInt(),q.value(1).toDouble(),QDate::fromString(q.value(2).toString(),Qt::ISODate),q.value(3).toString(),q.value(4).toBool(),q.value(5).toString()});
    if (!q.exec("SELECT target_amount FROM savings_goal WHERE goal_id=1")) { error=q.lastError().text(); return false; }
    if (q.next()) budget.goal.setTarget(q.value(0).toDouble());
    return true;
}
