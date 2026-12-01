#include "BudgetRepository.h"

#include <algorithm>

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "Database.h"
#include "Money.h"
#include "SavingsRepository.h"

namespace {

const char* DATE_FORMAT = "yyyy-MM-dd";

}  // namespace

BudgetRepository::BudgetRepository(Database& database) : database(database) {}

QString BudgetRepository::databaseConnection() const {
    return database.connection().connectionName();
}

bool BudgetRepository::isOpen() const {
    return database.isOpen();
}

QString BudgetRepository::lastError() const {
    return error.isEmpty() ? database.lastError() : error;
}

bool BudgetRepository::run(QSqlQuery& query) {
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    return true;
}

std::optional<Budget> BudgetRepository::load() {
    QSqlQuery termQuery(database.connection());
    // The term the user is on is the newest one.
    termQuery.prepare(
        "SELECT budget_id, total_amount, savings_amount, start_date, end_date, carry_over"
        " FROM budget ORDER BY budget_id DESC LIMIT 1");
    if (!run(termQuery) || !termQuery.next()) {
        return std::nullopt;
    }
    Budget budget;
    budget.setBudgetId(termQuery.value(0).toInt());
    budget.setCarryOver(termQuery.value(5).toInt() != 0);
    budget.setTerm(termQuery.value(1).toDouble(), termQuery.value(2).toDouble(),
                   QDate::fromString(termQuery.value(3).toString(), DATE_FORMAT),
                   QDate::fromString(termQuery.value(4).toString(), DATE_FORMAT));

    // Only this term's purchases: that is what keeps the last term's purchases out
    // of the totals after a new term has started.
    QSqlQuery expenseQuery(database.connection());
    expenseQuery.prepare(
        "SELECT expense_id, amount, date, description, category_id FROM expense WHERE budget_id = ? ORDER BY expense_id");
    expenseQuery.addBindValue(budget.getBudgetId());
    if (!run(expenseQuery)) {
        return std::nullopt;
    }
    while (expenseQuery.next()) {
        Expense expense;
        expense.id = expenseQuery.value(0).toInt();
        expense.amount = expenseQuery.value(1).toDouble();
        expense.date = QDate::fromString(expenseQuery.value(2).toString(), DATE_FORMAT);
        expense.description = expenseQuery.value(3).toString();
        if (!expenseQuery.isNull(4)) {
            expense.categoryId = expenseQuery.value(4).toInt();
        }
        budget.loadExpense(expense);
    }
    budget.restoreTermKey(QString::number(budget.getBudgetId()));
    SavingsRepository savings(*this);
    if (!savings.load(budget)) { error = savings.lastError(); return std::nullopt; }
    // carry_over is only the user's yes/no choice; the amount is worked out from
    // the term before this one, so it is never stored (final project ER diagram).
    if (budget.getCarryOver()) {
        const std::vector<TermSummary> terms = loadTerms();
        for (std::size_t i = 0; i < terms.size(); ++i) {
            if (terms[i].budgetId != budget.getBudgetId()) {
                continue;
            }
            budget.setCarriedOver(i + 1 < terms.size() ? std::max(0.0, terms[i + 1].left) : 0.0);
            break;
        }
    }
    return budget;
}

bool BudgetRepository::saveTerm(Budget& budget) {
    const Budget before = budget;
    auto db = database.connection();
    if (!db.transaction()) { error = db.lastError().text(); return false; }
    bool ok = saveTermRow(budget);
    SavingsRepository savings(*this);
    if (ok) {
        const QString key = QString::number(budget.getBudgetId());
        budget.restoreTermKey(key);
        ok = savings.save(budget, false);
        if (!ok) error = savings.lastError();
    }
    if (ok && db.commit()) return true;
    if (ok) error = db.lastError().text();
    db.rollback();
    budget = before;
    return false;
}

bool BudgetRepository::saveTermRow(Budget& budget) {
    QSqlQuery query(database.connection());
    if (budget.getBudgetId() == 0) {
        // A term that has just been started gets its own row, so the last term's
        // row and purchases stay with the last term.
        query.prepare(
            "INSERT INTO budget (total_amount, start_date, end_date, savings_amount, carry_over)"
            " VALUES (?, ?, ?, ?, ?)");
        query.addBindValue(budget.getReceivedAmount());
        query.addBindValue(budget.getStartDate().toString(DATE_FORMAT));
        query.addBindValue(budget.getNextTransferDate().toString(DATE_FORMAT));
        query.addBindValue(budget.getSavingsAmount());
        query.addBindValue(budget.getCarryOver() ? 1 : 0);
        if (!run(query)) {
            return false;
        }
        budget.setBudgetId(query.lastInsertId().toInt());
        return true;
    }

    query.prepare(
        "UPDATE budget SET total_amount = ?, start_date = ?, end_date = ?, savings_amount = ?,"
        " carry_over = ? WHERE budget_id = ?");
    query.addBindValue(budget.getReceivedAmount());
    query.addBindValue(budget.getStartDate().toString(DATE_FORMAT));
    query.addBindValue(budget.getNextTransferDate().toString(DATE_FORMAT));
    query.addBindValue(budget.getSavingsAmount());
    query.addBindValue(budget.getCarryOver() ? 1 : 0);
    query.addBindValue(budget.getBudgetId());
    if (!run(query)) {
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = "That term is no longer in the database.";
        return false;
    }
    return true;
}

bool BudgetRepository::insertExpense(int budgetId, const Expense& expense) {
    if (budgetId <= 0) {
        error = "Save the term before recording a purchase.";
        return false;
    }
    QSqlQuery query(database.connection());
    query.prepare(
        "INSERT INTO expense (expense_id, budget_id, amount, date, description, category_id) VALUES (?, ?, ?, ?, ?, ?)");
    query.addBindValue(expense.id);
    query.addBindValue(budgetId);
    query.addBindValue(expense.amount);
    query.addBindValue(expense.date.toString(DATE_FORMAT));
    query.addBindValue(expense.description);
    query.addBindValue(expense.categoryId ? QVariant(*expense.categoryId) : QVariant());
    return run(query);
}

bool BudgetRepository::updateExpense(const Expense& expense) {
    QSqlQuery query(database.connection());
    query.prepare("UPDATE expense SET amount = ?, date = ?, description = ?, category_id = ? WHERE expense_id = ?");
    query.addBindValue(expense.amount);
    query.addBindValue(expense.date.toString(DATE_FORMAT));
    query.addBindValue(expense.description);
    query.addBindValue(expense.categoryId ? QVariant(*expense.categoryId) : QVariant());
    query.addBindValue(expense.id);
    if (!run(query)) {
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = "That expense is no longer in the database.";
        return false;
    }
    return true;
}

bool BudgetRepository::deleteExpense(int expenseId) {
    QSqlQuery query(database.connection());
    query.prepare("DELETE FROM expense WHERE expense_id = ?");
    query.addBindValue(expenseId);
    if (!run(query)) {
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = "That expense is no longer in the database.";
        return false;
    }
    return true;
}

double BudgetRepository::totalSpent() {
    QSqlQuery query(database.connection());
    // The current term is the newest budget row; its purchases are the whole total,
    // with no date matching (M2 feedback).
    query.prepare(
        "SELECT COALESCE(SUM(amount), 0) FROM expense WHERE budget_id ="
        " (SELECT budget_id FROM budget ORDER BY budget_id DESC LIMIT 1)");
    if (!run(query) || !query.next()) {
        return 0.0;
    }
    return Money::roundToCents(query.value(0).toDouble());
}

int BudgetRepository::nextExpenseId() {
    QSqlQuery query(database.connection());
    // Across every term, because expense_id is the primary key of one table.
    query.prepare("SELECT COALESCE(MAX(expense_id), 0) + 1 FROM expense");
    if (!run(query) || !query.next()) {
        return 1;
    }
    return query.value(0).toInt();
}

std::vector<TermSummary> BudgetRepository::loadTerms() {
    std::vector<TermSummary> terms;
    QSqlQuery query(database.connection());
    // Oldest first so the carry-over can be chained term by term, then reversed
    // for the list. Purchases are added up by SQL for each term; nothing stores a
    // total or the money left.
    query.prepare(
        "SELECT b.budget_id, b.start_date, b.end_date, b.total_amount, b.savings_amount, b.carry_over,"
        " COALESCE((SELECT SUM(e.amount) FROM expense e WHERE e.budget_id = b.budget_id), 0)"
        " FROM budget b ORDER BY b.budget_id ASC");
    if (!run(query)) {
        return terms;
    }
    double previousLeft = 0.0;
    while (query.next()) {
        TermSummary term;
        term.budgetId = query.value(0).toInt();
        term.startDate = QDate::fromString(query.value(1).toString(), DATE_FORMAT);
        term.nextTransferDate = QDate::fromString(query.value(2).toString(), DATE_FORMAT);
        term.receivedAmount = query.value(3).toDouble();
        term.savingsAmount = query.value(4).toDouble();
        term.spent = Money::roundToCents(query.value(6).toDouble());
        const double carried = query.value(5).toInt() != 0 ? std::max(0.0, previousLeft) : 0.0;
        term.left = Money::roundToCents(term.receivedAmount - term.savingsAmount - term.spent + carried);
        previousLeft = term.left;
        terms.push_back(term);
    }
    std::reverse(terms.begin(), terms.end());
    return terms;
}
