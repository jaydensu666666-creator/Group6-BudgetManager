#include "CategoryController.h"

#include <algorithm>
#include <utility>

#include "Budget.h"
#include "Money.h"

CategoryController::CategoryController(Budget& budget, CategoryRepository& repository,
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
        double remaining = 0.0;
        if (limits->contains(category.id)) {
            limit = limits->value(category.id);
            overspent = std::max(0.0, Money::roundToCents(total - *limit));
            remaining = std::max(0.0, Money::roundToCents(*limit - total));
        }
        rows.push_back({category, total, share, limit, overspent, remaining});
    }
    return rows;
}

CategoryEditResult CategoryController::validateName(const QString& name, int exceptId) const {
    if (name.isEmpty() || name.size() > MAX_NAME_LENGTH || name.contains('\n') || name.contains('\r')) {
        return CategoryEditResult::InvalidName;
    }
    for (const auto& category : catalog) {
        if (category.id != exceptId && category.name.compare(name, Qt::CaseInsensitive) == 0) {
            return CategoryEditResult::DuplicateName;
        }
    }
    return CategoryEditResult::Saved;
}

std::vector<Category>::iterator CategoryController::findCategory(int categoryId) {
    return std::find_if(catalog.begin(), catalog.end(),
                        [categoryId](const Category& category) { return category.id == categoryId; });
}

CategoryEditResult CategoryController::addCategory(const QString& name) {
    const QString trimmed = name.trimmed();
    const auto validation = validateName(trimmed, 0);
    if (validation != CategoryEditResult::Saved) return validation;
    const auto id = repository.insertCategory(trimmed);
    if (!id) return CategoryEditResult::SaveFailed;
    catalog.insert(findCategory(uncategorized), {*id, trimmed});
    return CategoryEditResult::Saved;
}

CategoryEditResult CategoryController::renameCategory(int categoryId, const QString& name) {
    auto category = findCategory(categoryId);
    if (categoryId == uncategorized || category == catalog.end()) return CategoryEditResult::Unavailable;
    const QString trimmed = name.trimmed();
    const auto validation = validateName(trimmed, categoryId);
    if (validation != CategoryEditResult::Saved) return validation;
    if (!repository.renameCategory(categoryId, trimmed)) return CategoryEditResult::SaveFailed;
    category->name = trimmed;
    return CategoryEditResult::Saved;
}

CategoryEditResult CategoryController::deleteCategory(int categoryId) {
    const auto category = findCategory(categoryId);
    if (categoryId == uncategorized || category == catalog.end()) return CategoryEditResult::Unavailable;
    if (!repository.deleteCategory(categoryId)) return CategoryEditResult::SaveFailed;
    budget.clearExpenseCategory(categoryId);
    catalog.erase(category);
    return CategoryEditResult::Saved;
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
