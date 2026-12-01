#ifndef CATEGORY_CONTROLLER_H
#define CATEGORY_CONTROLLER_H

#include "CategoryRepository.h"

class Budget;

struct CategorySpending {
    Category category;
    double total;
    double share;
    std::optional<double> limit;
    double overspent;
};

enum class CategoryLimitResult { Saved, NoTerm, InvalidAmount, SaveFailed };

class CategoryController {
public:
    CategoryController(const Budget& budget, CategoryRepository& repository, std::vector<Category> categories);

    const std::vector<Category>& categories() const { return catalog; }
    QString categoryName(std::optional<int> categoryId) const;
    int uncategorizedId() const { return uncategorized; }
    int budgetId() const;
    std::optional<std::vector<CategorySpending>> spending() const;
    CategoryLimitResult setLimit(int categoryId, const QString& amountText);
    CategoryLimitResult removeLimit(int categoryId);
    QString lastError() const { return repository.lastError(); }

private:
    const Budget& budget;
    CategoryRepository& repository;
    std::vector<Category> catalog;
    int uncategorized = 0;
};

#endif
