#include "SavingsRepository.h"
#include "BudgetRepository.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
SavingsRepository::SavingsRepository(BudgetRepository& repository) : connection(repository.databaseConnection()) {}
bool SavingsRepository::execute(const QString& sql) {
    QSqlQuery q(QSqlDatabase::database(connection));
    if (q.exec(sql)) return true;
    error = q.lastError().text(); return false;
}
bool SavingsRepository::initialize() {
    return execute("CREATE TABLE IF NOT EXISTS savings_term (term_key TEXT PRIMARY KEY, amount REAL NOT NULL)") &&
           execute("CREATE TABLE IF NOT EXISTS income (income_id INTEGER PRIMARY KEY, term_key TEXT NOT NULL, amount REAL NOT NULL, date TEXT NOT NULL, description TEXT NOT NULL, saved INTEGER NOT NULL)") &&
           execute("CREATE TABLE IF NOT EXISTS savings_goal (id INTEGER PRIMARY KEY CHECK(id=1), target REAL NOT NULL)");
}
bool SavingsRepository::save(const Budget& budget) {
    auto db = QSqlDatabase::database(connection);
    if (!db.transaction()) { error = db.lastError().text(); return false; }
    auto run = [&](QSqlQuery& q) { if (q.exec()) return true; error = q.lastError().text(); return false; };
    QSqlQuery q(db);
    q.prepare("INSERT INTO savings_term VALUES (?,?) ON CONFLICT(term_key) DO UPDATE SET amount=excluded.amount");
    q.addBindValue(budget.getTermKey()); q.addBindValue(budget.getSavingsAmount());
    bool ok = run(q);
    for (const auto& income : budget.getIncomes()) {
        if (!ok) break;
        q.prepare("INSERT INTO income VALUES (?,?,?,?,?,?) ON CONFLICT(income_id) DO NOTHING");
        q.addBindValue(income.id); q.addBindValue(income.termKey); q.addBindValue(income.amount);
        q.addBindValue(income.date.toString(Qt::ISODate)); q.addBindValue(income.description);
        q.addBindValue(income.saved); ok = run(q);
    }
    if (ok) {
        q.prepare("INSERT INTO savings_goal VALUES (1,?) ON CONFLICT(id) DO UPDATE SET target=excluded.target");
        q.addBindValue(budget.goal.target); ok = run(q);
    }
    if (ok && db.commit()) return true;
    if (ok) error = db.lastError().text();
    db.rollback(); return false;
}
bool SavingsRepository::load(Budget& budget) {
    QSqlQuery q(QSqlDatabase::database(connection));
    q.prepare("SELECT COALESCE(SUM(amount),0) FROM savings_term WHERE term_key <> ?");
    q.addBindValue(budget.getTermKey());
    if (!q.exec() || !q.next()) { error = q.lastError().text(); return false; }
    budget.setPastSavings(q.value(0).toDouble());
    if (!q.exec("SELECT income_id, amount, date, description, saved, term_key FROM income ORDER BY income_id")) { error=q.lastError().text(); return false; }
    while(q.next()) budget.loadIncome({q.value(0).toInt(), q.value(1).toDouble(), QDate::fromString(q.value(2).toString(), Qt::ISODate), q.value(3).toString(), q.value(4).toBool(), q.value(5).toString()});
    if (!q.exec("SELECT target FROM savings_goal WHERE id=1")) { error=q.lastError().text(); return false; }
    if(q.next()) budget.goal.setTarget(q.value(0).toDouble());
    return true;
}
