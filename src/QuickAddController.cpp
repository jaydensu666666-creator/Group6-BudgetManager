#include "QuickAddController.h"

#include <QLocale>

namespace {
ExpenseActionResult unavailable(ExpenseActionError error) {
    ExpenseActionResult result;
    result.error = error;
    return result;
}
}

ExpenseActionResult QuickAddController::add(int expenseId, const QDate& today) {
    for (const auto& item : choices()) {
        if (item.id != expenseId) continue;
        auto result = expenses.addExpense(QLocale::c().toString(item.amount, 'f', 2), today, item.description, item.categoryId);
        if (result.ok) {
            lastQuickExpenseId = budget.getLastChange()->before.id;
            lastQuickRevision = budget.getChangeRevision();
        }
        return result;
    }
    return unavailable(ExpenseActionError::NotFound);
}

bool QuickAddController::canUndo() const {
    const auto change = budget.getLastChange();
    return lastQuickExpenseId && lastQuickRevision == budget.getChangeRevision() && change && change->type == ExpenseChange::Type::Added &&
           change->before.id == *lastQuickExpenseId;
}

ExpenseActionResult QuickAddController::undo() {
    if (!canUndo()) return unavailable(ExpenseActionError::NothingToUndo);
    auto result = expenses.undoLastChange();
    if (result.ok) lastQuickExpenseId.reset();
    return result;
}
