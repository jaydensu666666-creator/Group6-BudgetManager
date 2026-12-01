#ifndef BUDGET_H
#define BUDGET_H

#include <optional>
#include <vector>

#include <QDate>
#include <QString>
#include <QtGlobal>

#include "Expense.h"
#include "Income.h"
#include "SavingsGoal.h"

// Why a term setup was rejected. The controller turns each one into a message.
enum class TermError {
    None,
    ReceivedNotPositive,
    AmountTooLarge,
    SavingsNegative,
    SavingsMoreThanReceived,
    MissingDate,
    TransferNotAfterStart,
    ExpensesOutsideTerm,
    IncomeOutsideTerm,
};

// Why an expense change was rejected (S-6 in SPECIFICATIONS.md lists the rules).
enum class ExpenseError {
    None,
    AmountNotPositive,
    AmountTooLarge,
    InvalidDate,
    BeforeTermStart,
    OnOrAfterNextTransfer,
    DescriptionTooLong,
    DuplicateId,
    NotFound,
    NothingToUndo,
};

// The last add, correction or removal, kept so it can be undone (UR-7).
struct ExpenseChange {
    enum class Type { Added, Edited, Removed };
    Type type;
    Expense before;  // the expense as it was before the change (the new one for Added)
};

// What a planned purchase would do to this term's money, for the "Can I afford
// it?" page. The page shows the answer before the user spends anything.
struct AffordAnswer {
    bool ok = false;  // false when the term is not set up yet
    double price = 0.0;
    double moneyLeftAfter = 0.0;
    double leftThisWeekAfter = 0.0;
    bool stillLasts = true;  // the money would still last until the next transfer
    double perDayLessNeeded = 0.0;  // 0 while it still lasts, otherwise what to cut each day
};

// The money for one term: what the student received, what they set aside for
// saving, when the next transfer comes, and the expenses recorded in it.
// This is the Budget entity in our ER diagram (Term + Transfer in the P4 CRC).
//
// One Budget is one term: a Budget object holds this term's expenses and
// nothing else, and the database keeps one budget row per term (M2 feedback).
// A purchase belongs to its term by budget_id, never by its date, so moving a
// term's dates can not pull another term's purchases into it, and starting a
// new term leaves the old purchases and the old undo step behind.
// Totals are calculated from the list every time instead of being stored, so an
// edited or removed expense can never leave an old total behind (P5 feedback).
// Methods that depend on the date take "today" as a parameter so tests can fix it.
class Budget {
public:
    static constexpr int MAX_DESCRIPTION_LENGTH = 100;

    // A budget with no term set up yet.
    Budget() = default;

    // Walking-skeleton constructor: a term that starts today with no savings and
    // no next transfer date yet. Kept so the M1 tests still run unchanged.
    explicit Budget(double receivedAmount);

    // Planning the term
    // A start date on or after the current next transfer date starts the next
    // term: this term's expenses and its undo step are left with the old term.
    TermError setTerm(double receivedAmount, double savingsAmount,
                      const QDate& startDate, const QDate& nextTransferDate);
    bool hasTerm() const;
    // The row in the budget table this term is saved in, or 0 when it has not
    // been saved yet (a term that has just been started).
    int getBudgetId() const { return budgetId; }
    void setBudgetId(int id) { budgetId = id; }
    double getReceivedAmount() const { return receivedAmount; }
    double getSavingsAmount() const { return savingsAmount; }
    QDate getStartDate() const { return startDate; }
    QDate getNextTransferDate() const { return nextTransferDate; }
    // The user's yes/no choice to bring what was left from last term into this
    // one. The amount is calculated, never stored (final project ER diagram).
    bool getCarryOver() const { return carryOver; }
    void setCarryOver(bool value) { carryOver = value; }
    // The money carried over from last term, worked out from last term's row when
    // the term is loaded. It is not a column in the budget table.
    double getCarriedOver() const { return carriedOver; }
    void setCarriedOver(double amount) { carriedOver = amount; }

    // Recording money in and out
    ExpenseError checkExpense(double amount, const QDate& date, const QString& description) const;
    ExpenseError addExpense(const Expense& expense);
    bool addExpense(double amount);  // walking-skeleton shortcut, dated on the start date
    ExpenseError updateExpense(const Expense& changed);
    bool removeExpense(int expenseId);
    void clearExpenseCategory(int categoryId);
    std::optional<ExpenseChange> getLastChange() const { return lastChange; }
    // Reverses the last add, correction or removal (one step). An expense that no
    // longer fits the term is not put back; the change is then forgotten.
    ExpenseError undoLastChange();
    // Puts back an expense read from the database without checking it again,
    // so a saved expense never disappears just because the term was edited.
    void loadExpense(const Expense& expense);
    std::optional<Expense> findExpense(int expenseId) const;
    const std::vector<Expense>& getExpenses() const { return expenses; }  // this term
    std::vector<Expense> termExpensesNewestFirst() const;
    std::vector<Expense> frequentExpenses(int limit = 5) const;
    quint64 getChangeRevision() const { return changeRevision; }
    // Highest id in this term plus one. Purchase ids have to be unique across
    // every term, so the app asks BudgetRepository for the id of a new purchase;
    // this one is for a model used on its own (the walking skeleton and the tests).
    int nextExpenseId() const;
    // The date a new expense starts on: today, or the start date if the term has
    // not started yet. After the term ends it stays today, so the user is told to
    // start the next term instead of a purchase landing in the old one.
    QDate suggestedExpenseDate(const QDate& today) const;

    QString getTermKey() const { return termKey; }
    void restoreTermKey(const QString& key) { termKey = key; }
    SavingsError addIncome(const Income& income);
    const std::vector<Income>& getIncomes() const { return incomes; }
    void loadIncome(const Income& income) { incomes.push_back(income); }
    int nextIncomeId() const;
    double extraSpendable() const;
    double totalSaved() const;
    void setPastSavings(double amount) { pastSavings = amount; }
    SavingsGoal goal;

    // Checking where they stand
    double getSpendableAmount() const;  // received minus savings
    double getTotalExpenses() const;
    double getRemainingBudget() const;  // money left to spend this term
    bool isTermOver(const QDate& today) const;
    int daysUntilNextTransfer(const QDate& today) const;
    double spendingPerDay(const QDate& today) const;
    double projectedSpending(const QDate& today) const;
    bool willLastUntilNextTransfer(const QDate& today) const;
    QDate runOutDate(const QDate& today) const;  // invalid date when the money lasts
    QDate weekStart(const QDate& today) const;
    double weeklyAllowance(const QDate& today) const;
    double spentThisWeek(const QDate& today) const;
    double leftToSpendThisWeek(const QDate& today) const;
    // "Can I afford it?": what buying something at `price` today would leave.
    AffordAnswer checkAffordability(double price, const QDate& today) const;

private:
    QString termKey;
    std::vector<Income> incomes;
    double pastSavings = 0;
    bool isInTerm(const QDate& date) const;
    int budgetId = 0;
    double receivedAmount = 0.0;
    double savingsAmount = 0.0;
    QDate startDate;
    QDate nextTransferDate;
    bool carryOver = false;
    double carriedOver = 0.0;
    std::vector<Expense> expenses;
    std::optional<ExpenseChange> lastChange;
    quint64 changeRevision = 0;

    // Sum of expenses dated from `from` up to but not including `before`.
    // An invalid date means "no limit" on that side.
    double totalBetween(const QDate& from, const QDate& before) const;
    std::vector<Expense>::iterator findById(int expenseId);
    static bool fitsTerm(const QDate& date, const QDate& start, const QDate& nextTransfer);
};

#endif
