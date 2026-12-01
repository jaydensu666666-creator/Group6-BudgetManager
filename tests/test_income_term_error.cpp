#include "doctest.h"
#include "Budget.h"
#include "BudgetRepository.h"
#include "Database.h"
#include "TermController.h"

TEST_CASE("Term controller reports income outside edited dates and preserves the term") {
    Database database(":memory:");
    BudgetRepository repository(database);
    Budget budget;
    REQUIRE(budget.setTerm(500, 100, QDate(2026,11,1), QDate(2026,12,1)) == TermError::None);
    REQUIRE(repository.saveTerm(budget));
    REQUIRE(budget.addIncome({1,50,QDate(2026,11,10),"gift",false,{}}) == SavingsError::None);
    TermController controller(budget, repository);
    const auto result = controller.saveTerm("500", "100", QDate(2026,11,11), QDate(2026,12,1));
    CHECK_FALSE(result.ok);
    CHECK(result.error == TermSaveError::IncomeOutsideTerm);
    CHECK(budget.getStartDate() == QDate(2026,11,1));
    CHECK(budget.getRemainingBudget() == 450);
}
