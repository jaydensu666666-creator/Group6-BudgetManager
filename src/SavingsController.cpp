#include "SavingsController.h"
#include "Money.h"
SavingsResult SavingsController::addIncome(const QString& text, const QDate& date, const QString& note, bool saved) {
    if (!budget.hasTerm()) return SavingsResult::NoTerm;
    double amount;
    if (!Money::parse(text, amount)) return SavingsResult::InvalidAmount;
    Budget before = budget;
    auto error = budget.addIncome({budget.nextIncomeId(), amount, date, note, saved, {}});
    if (error == SavingsError::InvalidDate) return SavingsResult::InvalidDate;
    if (error == SavingsError::DescriptionTooLong) return SavingsResult::DescriptionTooLong;
    if (error != SavingsError::None) return SavingsResult::InvalidAmount;
    if (!repository.save(budget)) { budget = before; return SavingsResult::SaveFailed; }
    return SavingsResult::Success;
}
SavingsResult SavingsController::setGoal(const QString& text) {
    if (!budget.hasTerm()) return SavingsResult::NoTerm;
    double amount;
    Budget before = budget;
    if (!Money::parse(text, amount) || !budget.goal.setTarget(amount)) return SavingsResult::InvalidAmount;
    if (!repository.save(budget)) { budget = before; return SavingsResult::SaveFailed; }
    return SavingsResult::Success;
}
