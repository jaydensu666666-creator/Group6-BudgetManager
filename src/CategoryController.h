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
    double remaining;
};

enum class CategoryEditResult { Saved, InvalidName, DuplicateName, Unavailable, SaveFailed };

enum class CategoryLimitResult { Saved, NoTerm, InvalidAmount, SaveFailed };

class CategoryController {
public:
    static constexpr int MAX_NAME_LENGTH = 30;

    CategoryController(Budget& budget, CategoryRepository& repository, std::vector<Category> categories);

    const std::vector<Category>& categories() const { return catalog; }
    QString categoryName(std::optional<int> categoryId) const;
    int uncategorizedId() const { return uncategorized; }
    int budgetId() const;
    std::optional<std::vector<CategorySpending>> spending() const;
    CategoryEditResult addCategory(const QString& name);
    CategoryEditResult renameCategory(int categoryId, const QString& name);
    CategoryEditResult deleteCategory(int categoryId);
    CategoryLimitResult setLimit(int categoryId, const QString& amountText);
    CategoryLimitResult removeLimit(int categoryId);
    QString lastError() const { return repository.lastError(); }

private:
    CategoryEditResult validateName(const QString& name, int exceptId) const;
    std::vector<Category>::iterator findCategory(int categoryId);

    Budget& budget;
    CategoryRepository& repository;
    std::vector<Category> catalog;
    int uncategorized = 0;
};

#endif
