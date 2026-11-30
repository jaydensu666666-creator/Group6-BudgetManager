#include "QuickAddController.h"

#include <QLocale>

ActionResult QuickAddController::add(int expenseId, const QDate& today) {
    for (const auto& item : choices()) {
        if (item.id != expenseId) continue;
        auto result = expenses.addExpense(QLocale::c().toString(item.amount, 'f', 2), today, item.description);
        if (result.ok) {
            lastQuickExpenseId = budget.getLastChange()->before.id;
            lastQuickRevision = budget.getChangeRevision();
        }
        return result;
    }
    return ActionResult::failure(QString());
}

bool QuickAddController::canUndo() const {
    const auto change = budget.getLastChange();
    return lastQuickExpenseId && lastQuickRevision == budget.getChangeRevision() && change && change->type == ExpenseChange::Type::Added &&
           change->before.id == *lastQuickExpenseId;
}

ActionResult QuickAddController::undo() {
    if (!canUndo()) return ActionResult::failure(QString());
    auto result = expenses.undoLastChange();
    if (result.ok) lastQuickExpenseId.reset();
    return result;
}
