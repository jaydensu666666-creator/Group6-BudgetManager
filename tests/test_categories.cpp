#include "doctest.h"

#include <algorithm>

#include <QCoreApplication>
#include <QSqlQuery>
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
        auto budget = budgets.load();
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

TEST_CASE("Categories can be added, renamed and deleted across restarts") {
    requireQtApplication();
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const QString path = directory.filePath("budget.db");
    int food = 0;
    int travel = 0;
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        Budget budget;
        saveFirstTerm(budgets, budget);
        CategoryController controller(budget, categories, catalogFrom(categories));
        ExpenseController expenses(budget, budgets);
        food = categoryId(controller.categories(), "Food");
        CHECK(controller.addCategory("  ") == CategoryEditResult::InvalidName);
        CHECK(controller.addCategory(QString(31, 'x')) == CategoryEditResult::InvalidName);
        CHECK(controller.addCategory(" fOoD ") == CategoryEditResult::DuplicateName);
        CHECK(controller.renameCategory(food, "School") == CategoryEditResult::DuplicateName);
        CHECK(controller.deleteCategory(controller.uncategorizedId()) == CategoryEditResult::Unavailable);
        REQUIRE(controller.addCategory("  Travel  ") == CategoryEditResult::Saved);
        travel = categoryId(controller.categories(), "Travel");
        REQUIRE(controller.renameCategory(food, "Groceries") == CategoryEditResult::Saved);
        REQUIRE(expenses.addExpense("10", START, "Lunch", food).ok);
        REQUIRE(expenses.addExpense("15", START, "Trip", travel).ok);
        REQUIRE(controller.setLimit(travel, "25") == CategoryLimitResult::Saved);
        CHECK(rowFor(controller, travel).remaining == 10);
    }
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        auto catalog = categories.categories();
        REQUIRE(catalog);
        auto budget = budgets.load();
        REQUIRE(budget);
        CategoryController controller(*budget, categories, *catalog);
        ExpenseController expenses(*budget, budgets);
        CHECK(controller.categoryName(food) == "Groceries");
        CHECK(controller.categoryName(travel) == "Travel");
        REQUIRE(expenses.removeExpense(2).ok);
        REQUIRE(controller.deleteCategory(travel) == CategoryEditResult::Saved);
        REQUIRE(expenses.undoLastChange().ok);
        const auto restored = budget->findExpense(2);
        REQUIRE(restored);
        CHECK_FALSE(restored->categoryId);
        CHECK(rowFor(controller, controller.uncategorizedId()).total == 15);
        const auto limits = categories.limits(budget->getBudgetId());
        REQUIRE(limits);
        CHECK_FALSE(limits->contains(travel));
        REQUIRE(controller.deleteCategory(food) == CategoryEditResult::Saved);
        CHECK(rowFor(controller, controller.uncategorizedId()).total == 25);
    }
    {
        Database database(path);
        REQUIRE(database.isOpen());
        BudgetRepository budgets(database);
        CategoryRepository categories(database);
        const auto catalog = categories.categories();
        REQUIRE(catalog);
        CHECK(catalog->size() == 6);
        auto budget = budgets.load();
        REQUIRE(budget);
        CategoryController controller(*budget, categories, *catalog);
        CHECK(rowFor(controller, controller.uncategorizedId()).total == 25);
        CHECK_FALSE(budget->getExpenses().front().categoryId);
    }
}

TEST_CASE("Category deletion rolls back purchases and limits if the database rejects it") {
    requireQtApplication();
    Database database(":memory:");
    REQUIRE(database.isOpen());
    BudgetRepository budgets(database);
    CategoryRepository categories(database);
    Budget budget;
    saveFirstTerm(budgets, budget);
    CategoryController controller(budget, categories, catalogFrom(categories));
    ExpenseController expenses(budget, budgets);
    const int food = categoryId(controller.categories(), "Food");
    REQUIRE(expenses.addExpense("15", START, "Groceries", food).ok);
    REQUIRE(controller.setLimit(food, "25") == CategoryLimitResult::Saved);

    QSqlQuery query(database.connection());
    REQUIRE(query.exec("CREATE TEMP TRIGGER reject_category_delete BEFORE DELETE ON category "
                       "BEGIN SELECT RAISE(ABORT, 'category deletion failed'); END"));
    CHECK(controller.deleteCategory(food) == CategoryEditResult::SaveFailed);
    CHECK(controller.categoryName(food) == "Food");
    auto reloaded = budgets.load();
    REQUIRE(reloaded);
    REQUIRE(reloaded->getExpenses().size() == 1);
    CHECK(reloaded->getExpenses().front().categoryId == food);
    CHECK(rowFor(controller, food).limit == 25);
}
