#include "doctest.h"
#include "Budget.h"
#include "BudgetRepository.h"
#include "Database.h"
#include "ExpenseController.h"
#include "QuickAddController.h"
#include <QSqlQuery>
#include <QSqlDatabase>
// Author: Zhaorong Chen
namespace {
Budget quickTerm() { Budget b; b.setTerm(500,0,QDate(2026,11,1),QDate(2026,12,1)); return b; }
}
TEST_CASE("Quick add ranks purchases by frequency then newest date and id") {
    auto b=quickTerm();
    REQUIRE(b.addExpense({1,5,QDate(2026,11,10),"coffee"})==ExpenseError::None);
    REQUIRE(b.addExpense({2,5,QDate(2026,11,11),"coffee"})==ExpenseError::None);
    REQUIRE(b.addExpense({3,10,QDate(2026,11,12),"lunch"})==ExpenseError::None);
    REQUIRE(b.addExpense({4,20,QDate(2026,11,12),"book"})==ExpenseError::None);
    auto list=b.frequentExpenses(); REQUIRE(list.size()==3);
    CHECK(list[0].description=="coffee"); CHECK(list[0].id==2);
    CHECK(list[1].description=="book"); CHECK(list[2].description=="lunch");
    CHECK(b.frequentExpenses(0).empty()); CHECK(b.frequentExpenses(-1).empty());
    CHECK(b.frequentExpenses(1).size()==1);
}
TEST_CASE("Same note with a different amount is a separate shortcut and the list stops at five") {
    auto b=quickTerm();
    for(int i=1;i<=7;++i) REQUIRE(b.addExpense({i,double(i),QDate(2026,11,10),"coffee"})==ExpenseError::None);
    CHECK(b.frequentExpenses().size()==5); CHECK(b.frequentExpenses()[0].amount==7);
}
TEST_CASE("Quick add saves a new purchase for the supplied day and can be undone") {
    auto b=quickTerm(); Database database(":memory:"); BudgetRepository repo(database); REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b,repo); QuickAddController quick(b,expenses);
    REQUIRE(expenses.addExpense("5",QDate(2026,11,10),"coffee").ok);
    REQUIRE(quick.add(1,QDate(2026,11,15)).ok);
    REQUIRE(b.findExpense(2)); CHECK(b.findExpense(2)->date==QDate(2026,11,15));
    CHECK(b.getTotalExpenses()==10); CHECK(repo.totalSpent()==10);
    REQUIRE(expenses.undoLastChange().ok); CHECK(repo.totalSpent()==5); CHECK(b.getTotalExpenses()==5);
}
TEST_CASE("Quick add refuses stale shortcuts invalid days and ended terms") {
    auto b=quickTerm(); Database database(":memory:"); BudgetRepository repo(database); REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b,repo); QuickAddController quick(b,expenses);
    CHECK(quick.choices().empty()); CHECK_FALSE(quick.add(99,QDate(2026,11,10)).ok);
    REQUIRE(expenses.addExpense("5",QDate(2026,11,10),"").ok);
    CHECK_FALSE(quick.add(1,QDate()).ok); CHECK_FALSE(quick.add(1,QDate(2026,10,31)).ok);
    CHECK_FALSE(quick.add(1,QDate(2026,12,1)).ok); CHECK(b.getTotalExpenses()==5);
    REQUIRE(expenses.removeExpense(1).ok); CHECK(quick.choices().empty());
    CHECK_FALSE(quick.add(1,QDate(2026,11,15)).ok);
}
TEST_CASE("Quick add failures preserve the balance and previous undo step") {
    auto b=quickTerm(); Database database(":memory:"); BudgetRepository repo(database); REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b,repo); QuickAddController quick(b,expenses);
    REQUIRE(expenses.addExpense("5",QDate(2026,11,10),"coffee").ok);
    QSqlQuery query(QSqlDatabase::database(repo.databaseConnection())); REQUIRE(query.exec("PRAGMA query_only=ON"));
    CHECK_FALSE(quick.add(1,QDate(2026,11,11)).ok);
    CHECK(b.getTotalExpenses()==5); REQUIRE(b.getLastChange()); CHECK(b.getLastChange()->before.id==1);
}
TEST_CASE("Quick add is rebuilt from saved purchases after reopening") {
    auto b=quickTerm(); Database database(":memory:"); BudgetRepository repo(database); REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b,repo); REQUIRE(expenses.addExpense("10",QDate(2026,11,10),"lunch").ok);
    auto loaded=repo.load(); REQUIRE(loaded);
    CHECK(loaded->frequentExpenses().size()==1);
    REQUIRE(loaded->setTerm(500,0,QDate(2026,12,1),QDate(2027,1,1))==TermError::None);
    CHECK(loaded->frequentExpenses().empty());
}

TEST_CASE("Editing removing and undoing purchases rebuilds the shortcuts") {
    auto b = quickTerm();
    Database database(":memory:"); BudgetRepository repo(database);
    REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b, repo);
    QuickAddController quick(b, expenses);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,10), "coffee").ok);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,11), "coffee").ok);
    CHECK(quick.choices().size() == 1);
    REQUIRE(expenses.updateExpense(2, "7", QDate(2026,11,11), "tea").ok);
    CHECK(quick.choices().size() == 2);
    CHECK(quick.choices()[0].description == "tea");
    REQUIRE(expenses.undoLastChange().ok);
    CHECK(quick.choices().size() == 1);
    REQUIRE(expenses.removeExpense(2).ok);
    CHECK(quick.choices()[0].id == 1);
    REQUIRE(expenses.undoLastChange().ok);
    CHECK(quick.choices()[0].id == 2);
}

TEST_CASE("Quick add can be undone directly once and cannot undo another page's change") {
    auto b = quickTerm();
    Database database(":memory:"); BudgetRepository repo(database);
    REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b, repo);
    QuickAddController quick(b, expenses);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,10), "coffee").ok);
    CHECK_FALSE(quick.canUndo());
    CHECK_FALSE(quick.undo().ok);
    REQUIRE(quick.add(1, QDate(2026,11,11)).ok);
    CHECK(quick.canUndo());
    REQUIRE(quick.undo().ok);
    CHECK(b.getTotalExpenses() == 5);
    CHECK(repo.totalSpent() == 5);
    CHECK_FALSE(quick.canUndo());
    CHECK_FALSE(quick.undo().ok);
    REQUIRE(quick.add(1, QDate(2026,11,11)).ok);
    REQUIRE(expenses.addExpense("7", QDate(2026,11,12), "tea").ok);
    CHECK_FALSE(quick.canUndo());
    CHECK_FALSE(quick.undo().ok);
    CHECK(b.getTotalExpenses() == 17);
}

TEST_CASE("A failed direct undo keeps the quick purchase and permits retry") {
    auto b = quickTerm();
    Database database(":memory:"); BudgetRepository repo(database);
    REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b, repo);
    QuickAddController quick(b, expenses);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,10), "coffee").ok);
    REQUIRE(quick.add(1, QDate(2026,11,11)).ok);
    QSqlQuery query(QSqlDatabase::database(repo.databaseConnection()));
    REQUIRE(query.exec("PRAGMA query_only=ON"));
    CHECK_FALSE(quick.undo().ok);
    CHECK(b.getTotalExpenses() == 10);
    CHECK(quick.canUndo());
    REQUIRE(query.exec("PRAGMA query_only=OFF"));
    REQUIRE(quick.undo().ok);
    CHECK(b.getTotalExpenses() == 5);
}

TEST_CASE("Reusing an expense id does not let quick add undo a different operation") {
    auto b = quickTerm();
    Database database(":memory:"); BudgetRepository repo(database);
    REQUIRE(repo.saveTerm(b));
    ExpenseController expenses(b, repo);
    QuickAddController quick(b, expenses);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,10), "coffee").ok);
    REQUIRE(quick.add(1, QDate(2026,11,11)).ok);
    REQUIRE(expenses.undoLastChange().ok);
    REQUIRE(expenses.addExpense("5", QDate(2026,11,11), "coffee").ok);
    CHECK_FALSE(quick.canUndo());
    CHECK_FALSE(quick.undo().ok);
    CHECK(b.getTotalExpenses() == 10);
}
