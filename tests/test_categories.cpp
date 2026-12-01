#include "doctest.h"

#include <algorithm>

#include <QCoreApplication>
#include <QTemporaryDir>

#include "Budget.h"
#include "BudgetRepository.h"
#include "CategoryController.h"
#include "Database.h"
#include "ExpenseController.h"
#include "QuickAddController.h"
#include "TermController.h"

namespace {
const QDate START(2020, 11, 1);
const QDate NEXT_TRANSFER(2020, 12, 1);

void requireQtApplication() {
    static int argc = 1;
    static char name[] = "test_build";
    static char* argv[] = {name, nullptr};
    static QCoreApplication* app =
        QCoreApplication::instance() ? nullptr : new QCoreApplication(argc, argv);
    (void)app;
}

std::vector<Category> catalogFrom(CategoryRepository& repository) {
    const auto catalog = repository.categories();
    REQUIRE(catalog);
    REQUIRE(catalog->size() == 7);
    return *catalog;
}

int categoryId(const std::vector<Category>& catalog, const QString& name) {
    const auto found = std::find_if(catalog.begin(), catalog.end(),
                                    [&](const Category& category) { return category.name == name; });
    REQUIRE(found != catalog.end());
    return found->id;
}

CategorySpending rowFor(const CategoryController& controller, int id) {
    const auto rows = controller.spending();
    REQUIRE(rows);
    const auto found = std::find_if(rows->begin(), rows->end(),
                                    [id](const CategorySpending& row) { return row.category.id == id; });
    REQUIRE(found != rows->end());
    return *found;
}

void saveFirstTerm(BudgetRepository& repository, Budget& budget) {
    REQUIRE(budget.setTerm(500, 0, START, NEXT_TRANSFER) == TermError::None);
    REQUIRE(repository.saveTerm(budget));
}
}  // namespace

TEST_CASE("Purchase categories survive Quick Add, edits, removal undo and a database reopen") {
    requireQtApplication();
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const QString path = directory.filePath("budget.db");
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto catalog = catalogFrom(categories);
        const int food = categoryId(catalog, "Food");
        const int school = categoryId(catalog, "School");
        Budget budget;
        saveFirstTerm(budgets, budget);
        ExpenseController expenses(budget, budgets);
        QuickAddController quick(budget, expenses);

        const auto foodPurchase = expenses.addExpense("10", START, "Campus shop", food);
        REQUIRE(foodPurchase.ok);
        const int foodId = foodPurchase.expense.id;
        REQUIRE(expenses.addExpense("10", START, "Campus shop", school).ok);
        REQUIRE(quick.choices().size() == 2);
        REQUIRE(quick.add(foodId, START.addDays(1)).ok);
        CHECK(budget.termExpensesNewestFirst().front().categoryId == food);
        REQUIRE(quick.undo().ok);
        CHECK(budgets.totalSpent() == 20);
        REQUIRE(quick.add(foodId, START.addDays(1)).ok);

        REQUIRE(expenses.updateExpense(foodId, "10", START, "Campus shop", school).ok);
        const auto edited = budgets.load();
        REQUIRE(edited);
        const auto editedPurchase = edited->findExpense(foodId);
        REQUIRE(editedPurchase);
        CHECK(editedPurchase->categoryId == school);
        REQUIRE(expenses.undoLastChange().ok);
        const auto restored = budgets.load();
        REQUIRE(restored);
        const auto restoredPurchase = restored->findExpense(foodId);
        REQUIRE(restoredPurchase);
        CHECK(restoredPurchase->categoryId == food);
        REQUIRE(expenses.removeExpense(foodId).ok);
        REQUIRE(expenses.undoLastChange().ok);
        REQUIRE(expenses.addExpense("30", START, "Old purchase").ok);
    }
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto catalog = catalogFrom(categories);
        const auto budget = budgets.load();
        REQUIRE(budget);
        CategoryController controller(*budget, categories, catalog);
        const int food = categoryId(catalog, "Food");
        const int school = categoryId(catalog, "School");
        CHECK(budget->termExpensesNewestFirst().front().categoryId == food);
        CHECK(rowFor(controller, food).total == 20);
        CHECK(rowFor(controller, school).total == 10);
        const auto uncategorized = rowFor(controller, controller.uncategorizedId());
        CHECK(uncategorized.category.name == "Uncategorized");
        CHECK(uncategorized.total == 30);
        CHECK(uncategorized.share == doctest::Approx(0.5));
        CHECK(controller.categoryName(std::nullopt) == "Uncategorized");
    }
}

TEST_CASE("Category limits survive restart, allow overspending and stay with their term") {
    requireQtApplication();
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const QString path = directory.filePath("budget.db");
    int firstTermId = 0;
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto catalog = catalogFrom(categories);
        const int transport = categoryId(catalog, "Transport");
        Budget budget;
        saveFirstTerm(budgets, budget);
        firstTermId = budget.getBudgetId();
        CategoryController controller(budget, categories, catalog);
        ExpenseController expenses(budget, budgets);

        CHECK(rowFor(controller, transport).share == 0);
        REQUIRE(controller.setLimit(transport, "12") == CategoryLimitResult::Saved);
        CHECK(controller.setLimit(transport, "-5") == CategoryLimitResult::InvalidAmount);
        REQUIRE(controller.setLimit(transport, "$10.50") == CategoryLimitResult::Saved);
        REQUIRE(expenses.addExpense("15", START, "Train", transport).ok);
        CHECK(rowFor(controller, transport).overspent == doctest::Approx(4.5));
    }
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto catalog = catalogFrom(categories);
        const int transport = categoryId(catalog, "Transport");
        auto budget = budgets.load();
        REQUIRE(budget);
        CategoryController controller(*budget, categories, catalog);
        CHECK(rowFor(controller, transport).limit == 10.5);
        CHECK(rowFor(controller, transport).overspent == doctest::Approx(4.5));

        TermController terms(*budget, budgets);
        const auto next = terms.saveTerm("600", "", NEXT_TRANSFER, NEXT_TRANSFER.addMonths(1));
        REQUIRE(next.ok);
        CHECK(next.startedNewTerm);
        CHECK_FALSE(rowFor(controller, transport).limit);
        CHECK(rowFor(controller, transport).total == 0);
        REQUIRE(controller.setLimit(transport, "0") == CategoryLimitResult::Saved);
        CHECK(rowFor(controller, transport).limit == 0.0);
        REQUIRE(controller.removeLimit(transport) == CategoryLimitResult::Saved);
        CHECK_FALSE(rowFor(controller, transport).limit);
        const auto oldLimits = categories.limits(firstTermId);
        REQUIRE(oldLimits);
        CHECK(oldLimits->value(transport) == 10.5);
    }
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto latest = budgets.load();
        REQUIRE(latest);
        const auto limits = categories.limits(latest->getBudgetId());
        REQUIRE(limits);
        CHECK(limits->isEmpty());
    }
}
