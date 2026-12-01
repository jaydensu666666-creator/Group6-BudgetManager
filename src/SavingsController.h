#ifndef SAVINGS_CONTROLLER_H
#define SAVINGS_CONTROLLER_H
#include "Budget.h"
#include "SavingsRepository.h"
enum class SavingsResult { Success, NoTerm, InvalidAmount, InvalidDate, DescriptionTooLong, SaveFailed };
// Author: Zhaorong Chen. Views own user-facing messages.
class SavingsController {
public:
    SavingsController(Budget& budget, SavingsRepository& repository) : budget(budget), repository(repository) {}
    SavingsResult addIncome(const QString& amount, const QDate& date, const QString& note, bool saved);
    SavingsResult setGoal(const QString& amount);
    const Budget& snapshot() const { return budget; }
private:
    Budget& budget;
    SavingsRepository& repository;
};
#endif
