#include "doctest.h"
#include "Budget.h"
#include "BudgetRepository.h"
#include "Database.h"
#include "SavingsController.h"
#include <QTemporaryDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <limits>
// Author: Zhaorong Chen
namespace {
Budget term() {
    Budget b;
    REQUIRE(b.setTerm(500, 100, QDate(2026,11,1), QDate(2026,12,1)) == TermError::None);
    return b;
}
Income income(int id, double amount, bool saved=false) {
    return {id, amount, QDate(2026,11,10), "  gift  ", saved, {}};
}
}
TEST_CASE("Extra money chosen for spending updates the balance and weekly allowance") {
    auto b=term();
    double before=b.weeklyAllowance(QDate(2026,11,10));
    REQUIRE(b.addIncome(income(1, 50))==SavingsError::None);
    CHECK(b.getSpendableAmount()==doctest::Approx(450));
    CHECK(b.getRemainingBudget()==doctest::Approx(450));
    CHECK(b.weeklyAllowance(QDate(2026,11,10)) > before);
    CHECK(b.totalSaved()==doctest::Approx(100));
    CHECK(b.getIncomes()[0].description=="gift");
}
TEST_CASE("Saved extra money advances the goal without increasing spending money") {
    auto b=term();
    REQUIRE(b.goal.setTarget(200));
    REQUIRE(b.addIncome(income(1,75,true))==SavingsError::None);
    CHECK(b.totalSaved()==doctest::Approx(175));
    CHECK(b.goal.missing(b.totalSaved())==doctest::Approx(25));
    CHECK(b.getSpendableAmount()==doctest::Approx(400));
    REQUIRE(b.addIncome(income(2,50,true))==SavingsError::None);
    CHECK(b.goal.missing(b.totalSaved())==0);
}
TEST_CASE("Income rejects invalid amounts without changing totals") {
    auto b=term();
    for(double amount : {0.0,-1.0,0.001,1000000.01,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        CHECK(b.addIncome(income(1,amount))==SavingsError::InvalidAmount);
        CHECK(b.getIncomes().empty());
    }
    CHECK(b.addIncome(income(1,0.01))==SavingsError::None);
    CHECK(b.addIncome(income(2,1000000))==SavingsError::None);
}
TEST_CASE("Income validates dates notes and unique ids") {
    auto b=term(); auto item=income(1,20);
    for(auto date : {QDate(),QDate(2026,10,31),QDate(2026,12,1)}) {
        item.date=date; CHECK(b.addIncome(item)==SavingsError::InvalidDate);
    }
    item.date=QDate(2026,11,1); item.description=QString(101,'x');
    CHECK(b.addIncome(item)==SavingsError::DescriptionTooLong);
    item.description=QString(100,'x');
    REQUIRE(b.addIncome(item)==SavingsError::None);
    CHECK(b.addIncome(item)==SavingsError::DuplicateId);
    item.id=2; item.date=QDate(2026,11,30);
    CHECK(b.addIncome(item)==SavingsError::None);
    Budget empty; CHECK(empty.addIncome(income(1,1))==SavingsError::NoTerm);
}
TEST_CASE("Savings goal accepts cents zero and maximum and rejects invalid targets") {
    SavingsGoal goal;
    REQUIRE(goal.setTarget(12.345)); CHECK(goal.target==doctest::Approx(12.35));
    for(double amount : {-1.0,1000000.01,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        CHECK_FALSE(goal.setTarget(amount)); CHECK(goal.target==doctest::Approx(12.35));
    }
    CHECK(goal.setTarget(1000000)); CHECK(goal.setTarget(0)); CHECK(goal.missing(50)==0);
}
TEST_CASE("A new term keeps savings but does not bring old extra spending money back") {
    auto b=term();
    REQUIRE(b.addIncome(income(1,40))==SavingsError::None);
    REQUIRE(b.addIncome(income(2,60,true))==SavingsError::None);
    const auto key=b.getTermKey();
    REQUIRE(b.setTerm(600,50,QDate(2026,11,1),QDate(2026,12,1))==TermError::None);
    CHECK(b.getTermKey()==key);
    REQUIRE(b.setTerm(500,20,QDate(2026,12,1),QDate(2027,1,1))==TermError::None);
    CHECK(b.getTermKey()!=key);
    CHECK(b.extraSpendable()==0);
    CHECK(b.totalSaved()==doctest::Approx(130));
    REQUIRE(b.setTerm(500,20,QDate(2026,11,1),QDate(2027,1,1))==TermError::None);
    CHECK(b.extraSpendable()==0);
}
TEST_CASE("Income savings and goal survive reopening and term changes") {
    QTemporaryDir dir; REQUIRE(dir.isValid()); QString path=dir.filePath("budget.db");
    {
        Database database(path); BudgetRepository repo(database); REQUIRE(repo.isOpen()); auto b=term(); REQUIRE(repo.saveTerm(b));
        SavingsRepository storage(repo); SavingsController c(b,storage);
        REQUIRE(c.addIncome("$1,200.50",QDate(2026,11,10),"gift",false)==SavingsResult::Success);
        REQUIRE(c.addIncome("50",QDate(2026,11,10),"saved",true)==SavingsResult::Success);
        REQUIRE(c.setGoal("1000")==SavingsResult::Success);
    }
    {
        Database database(path); BudgetRepository repo(database); auto loaded=repo.load(); REQUIRE(loaded); auto b=*loaded;
        CHECK(b.getRemainingBudget()==doctest::Approx(1600.50));
        CHECK(b.totalSaved()==doctest::Approx(150)); CHECK(b.goal.target==1000);
        REQUIRE(b.setTerm(500,20,QDate(2026,12,1),QDate(2027,1,1))==TermError::None);
        REQUIRE(repo.saveTerm(b));
    }
    {
        Database database(path); BudgetRepository repo(database); auto b=repo.load(); REQUIRE(b);
        CHECK(b->extraSpendable()==0); CHECK(b->totalSaved()==doctest::Approx(170));
        CHECK(b->goal.target==1000); CHECK(b->getIncomes().size()==2);
    }
}
TEST_CASE("Controller rejects malformed input and rolls back when saving fails") {
    Database database(":memory:"); BudgetRepository repo(database); auto b=term(); REQUIRE(repo.saveTerm(b));
    SavingsRepository storage(repo); SavingsController c(b,storage);
    CHECK(c.addIncome("1e5",QDate(2026,11,10),"",false)==SavingsResult::InvalidAmount);
    CHECK(c.setGoal("12,50")==SavingsResult::InvalidAmount);
    QSqlQuery query(QSqlDatabase::database(repo.databaseConnection())); REQUIRE(query.exec("PRAGMA query_only=ON"));
    CHECK(c.addIncome("50",QDate(2026,11,10),"",true)==SavingsResult::SaveFailed);
    CHECK(b.getIncomes().empty()); CHECK(b.totalSaved()==100);
    CHECK(c.setGoal("100")==SavingsResult::SaveFailed); CHECK(b.goal.target==0);
}
TEST_CASE("Savings changes require a configured term") {
    Budget b; Database database(":memory:"); BudgetRepository repo(database); SavingsRepository storage(repo); SavingsController c(b,storage);
    CHECK(c.addIncome("10",QDate::currentDate(),"",false)==SavingsResult::NoTerm);
    CHECK(c.setGoal("100")==SavingsResult::NoTerm);
}

TEST_CASE("An existing MVP database is upgraded without losing its expense or term") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    QString path = dir.filePath("old.db");
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", "legacy_savings_test");
        db.setDatabaseName(path);
        REQUIRE(db.open());
        QSqlQuery query(db);
        REQUIRE(query.exec("CREATE TABLE budget (budget_id INTEGER PRIMARY KEY, total_amount REAL, start_date TEXT, end_date TEXT, savings_amount REAL)"));
        REQUIRE(query.exec("CREATE TABLE expense (expense_id INTEGER PRIMARY KEY, budget_id INTEGER, amount REAL, date TEXT, description TEXT)"));
        REQUIRE(query.exec("INSERT INTO budget VALUES (1,500,'2026-11-01','2026-12-01',100)"));
        REQUIRE(query.exec("INSERT INTO expense VALUES (1,1,25,'2026-11-10','lunch')"));
        db.close();
    }
    QSqlDatabase::removeDatabase("legacy_savings_test");
    QString key;
    {
        Database database(path); BudgetRepository repo(database);
        REQUIRE(repo.isOpen());
        auto b = repo.load();
        REQUIRE(b);
        CHECK(b->getTotalExpenses() == 25);
        CHECK(b->getRemainingBudget() == 375);
        key = b->getTermKey();
        CHECK_FALSE(key.isEmpty());
        SavingsRepository storage(repo);
        SavingsController controller(*b, storage);
        REQUIRE(controller.addIncome("12.345", QDate(2026,11,10), "gift", false) == SavingsResult::Success);
        CHECK(b->extraSpendable() == doctest::Approx(12.35));
    }
    {
        Database database(path); BudgetRepository repo(database);
        auto b = repo.load();
        REQUIRE(b);
        CHECK(b->getTermKey() == key);
        CHECK(b->getTotalExpenses() == 25);
        CHECK(b->extraSpendable() == doctest::Approx(12.35));
        CHECK(b->totalSaved() == 100);
    }
}

TEST_CASE("Editing the current term cannot leave recorded income outside its dates") {
    auto b = term();
    REQUIRE(b.addIncome(income(1, 50)) == SavingsError::None);
    const auto key = b.getTermKey();
    CHECK(b.setTerm(500, 100, QDate(2026,11,11), QDate(2026,12,1)) == TermError::IncomeOutsideTerm);
    CHECK(b.setTerm(500, 100, QDate(2026,11,1), QDate(2026,11,10)) == TermError::IncomeOutsideTerm);
    CHECK(b.getTermKey() == key);
    CHECK(b.getStartDate() == QDate(2026,11,1));
    CHECK(b.getRemainingBudget() == 450);
}

TEST_CASE("Saving a term rolls back its row if saving the goal fails") {
    Database database(":memory:");
    BudgetRepository repo(database);
    auto b = term();
    REQUIRE(repo.saveTerm(b));
    const auto id = b.getBudgetId();
    const auto key = b.getTermKey();
    QSqlQuery query(database.connection());
    REQUIRE(query.exec("CREATE TRIGGER reject_goal BEFORE UPDATE ON savings_goal BEGIN SELECT RAISE(ABORT, 'goal rejected'); END"));
    REQUIRE(b.setTerm(700, 100, QDate(2026,11,1), QDate(2026,12,1)) == TermError::None);
    CHECK_FALSE(repo.saveTerm(b));
    CHECK(b.getBudgetId() == id);
    CHECK(b.getTermKey() == key);
    auto loaded = repo.load();
    REQUIRE(loaded);
    CHECK(loaded->getReceivedAmount() == 500);
    REQUIRE(query.exec("DROP TRIGGER reject_goal"));
    REQUIRE(repo.saveTerm(b));
    loaded = repo.load();
    REQUIRE(loaded);
    CHECK(loaded->getReceivedAmount() == 700);
}
