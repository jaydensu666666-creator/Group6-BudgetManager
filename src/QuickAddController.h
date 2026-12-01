#ifndef QUICK_ADD_CONTROLLER_H
#define QUICK_ADD_CONTROLLER_H
#include "Budget.h"
#include "ExpenseController.h"
// Author: Zhaorong Chen. Reuse the normal save and undo path.
class QuickAddController {
public:
    QuickAddController(Budget& budget, ExpenseController& expenses) : budget(budget), expenses(expenses) {}
    std::vector<Expense> choices() const { return budget.frequentExpenses(); }
    ExpenseActionResult add(int expenseId, const QDate& today);
    bool canUndo() const;
    ExpenseActionResult undo();
private:
    std::optional<int> lastQuickExpenseId;
    quint64 lastQuickRevision = 0;
    Budget& budget;
    ExpenseController& expenses;
};
#endif
