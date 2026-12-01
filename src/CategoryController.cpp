#include "CategoryController.h"

#include <algorithm>
#include <utility>

#include "Budget.h"
#include "Money.h"

CategoryController::CategoryController(const Budget& budget, CategoryRepository& repository,
                                       std::vector<Category> categories)
    : budget(budget), repository(repository), catalog(std::move(categories)) {
    for (const auto& category : catalog) {
        if (category.name == "Uncategorized") {
            uncategorized = category.id;
            break;
        }
    }
}

QString CategoryController::categoryName(std::optional<int> categoryId) const {
    for (const auto& category : catalog) {
        if (categoryId == category.id) {
            return category.name;
        }
    }
    return "Uncategorized";
}

int CategoryController::budgetId() const {
    return budget.getBudgetId();
}

std::optional<std::vector<CategorySpending>> CategoryController::spending() const {
    auto limits = repository.limits(budgetId());
    if (!limits) {
        return std::nullopt;
    }
    QMap<int, double> totals;
    for (const auto& expense : budget.getExpenses()) {
        totals[expense.categoryId.value_or(uncategorized)] += expense.amount;
    }
    const double termTotal = budget.getTotalExpenses();
    std::vector<CategorySpending> rows;
    for (const auto& category : catalog) {
        const double total = Money::roundToCents(totals.value(category.id));
        const double share = termTotal > 0.0 ? total / termTotal : 0.0;
        std::optional<double> limit;
        double overspent = 0.0;
        if (limits->contains(category.id)) {
            limit = limits->value(category.id);
            overspent = std::max(0.0, Money::roundToCents(total - *limit));
        }
        rows.push_back({category, total, share, limit, overspent});
    }
    return rows;
}

CategoryLimitResult CategoryController::setLimit(int categoryId, const QString& amountText) {
    if (!budgetId()) {
        return CategoryLimitResult::NoTerm;
    }
    double amount;
    if (!Money::parse(amountText, amount) || amount < 0.0 || amount > Money::MAX_AMOUNT) {
        return CategoryLimitResult::InvalidAmount;
    }
    return repository.setLimit(budgetId(), categoryId, amount)
        ? CategoryLimitResult::Saved : CategoryLimitResult::SaveFailed;
}

CategoryLimitResult CategoryController::removeLimit(int categoryId) {
    if (!budgetId()) {
        return CategoryLimitResult::NoTerm;
    }
    return repository.removeLimit(budgetId(), categoryId)
        ? CategoryLimitResult::Saved : CategoryLimitResult::SaveFailed;
}
