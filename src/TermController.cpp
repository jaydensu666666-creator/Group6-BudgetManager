#include "TermController.h"

#include <algorithm>

#include "Budget.h"
#include "BudgetRepository.h"
#include "Money.h"

namespace {

// The model's reasons are part of what the view can show; this keeps the
// controller's result free of any sentence.
TermSaveError toSaveError(TermError error) {
    switch (error) {
    case TermError::ReceivedNotPositive:
        return TermSaveError::ReceivedNotPositive;
    case TermError::AmountTooLarge:
        return TermSaveError::AmountTooLarge;
    case TermError::SavingsNegative:
        return TermSaveError::SavingsNegative;
    case TermError::SavingsMoreThanReceived:
        return TermSaveError::SavingsMoreThanReceived;
    case TermError::MissingDate:
        return TermSaveError::MissingDate;
    case TermError::TransferNotAfterStart:
        return TermSaveError::TransferNotAfterStart;
    case TermError::ExpensesOutsideTerm:
        return TermSaveError::ExpensesOutsideTerm;
    case TermError::IncomeOutsideTerm:
        return TermSaveError::IncomeOutsideTerm;
    case TermError::None:
        break;
    }
    return TermSaveError::None;
}

}  // namespace

TermController::TermController(Budget& budget, BudgetRepository& repository)
    : budget(budget), repository(repository) {}

TermSaveResult TermController::saveTerm(const QString& receivedText, const QString& savingsText,
                                        const QDate& startDate, const QDate& nextTransferDate) {
    TermSaveResult result;
    double received = 0.0;
    if (!Money::parse(receivedText, received)) {
        result.error = TermSaveError::BadReceivedText;
        return result;
    }
    // Leaving savings empty means the student is not setting anything aside.
    double savings = 0.0;
    if (!savingsText.trimmed().isEmpty() && !Money::parse(savingsText, savings)) {
        result.error = TermSaveError::BadSavingsText;
        return result;
    }

    // A start on or after the next transfer date begins the next term. Only allow that once
    // the transfer has arrived, so this term's expenses are not hidden while it is still running.
    const bool startsNextTerm = budget.hasTerm() && startDate >= budget.getNextTransferDate();
    if (startsNextTerm && !budget.isTermOver(QDate::currentDate())) {
        result.error = TermSaveError::TransferNotArrived;
        result.currentTermEnd = budget.getNextTransferDate().addDays(-1);
        result.nextTransferDate = budget.getNextTransferDate();
        return result;
    }

    const Budget before = budget;
    const TermError error = budget.setTerm(received, savings, startDate, nextTransferDate);
    if (error != TermError::None) {
        result.error = toSaveError(error);
        return result;
    }
    if (!repository.saveTerm(budget)) {
        budget = before;  // keep the screen and the database telling the same story
        result.error = TermSaveError::SaveFailed;
        result.saveError = repository.lastError();
        return result;
    }
    result.ok = true;
    result.startedNewTerm = startsNextTerm;
    result.spendableAmount = budget.getSpendableAmount();
    result.remainingAmount = budget.getRemainingBudget();
    return result;
}

TermInfo TermController::currentTerm(const QDate& today) const {
    TermInfo info;
    info.hasTerm = budget.hasTerm();
    info.termOver = budget.isTermOver(today);
    info.receivedAmount = budget.getReceivedAmount();
    info.savingsAmount = budget.getSavingsAmount();
    info.remainingAmount = budget.getRemainingBudget();
    info.startDate = budget.getStartDate();
    info.nextTransferDate = budget.getNextTransferDate();
    return info;
}

NextTermResult TermController::startNextTerm(bool carryOver, const QDate& today) {
    NextTermResult result;
    if (!budget.hasTerm()) {
        result.error = TermSaveError::NoTerm;
        return result;
    }
    if (!budget.isTermOver(today)) {
        result.error = TermSaveError::TransferNotArrived;
        result.currentTermEnd = budget.getNextTransferDate().addDays(-1);
        result.nextTransferDate = budget.getNextTransferDate();
        return result;
    }

    const Budget before = budget;
    // What is left last term, worked out the same way BudgetRepository does when
    // it loads the term again: money that can be spent (including what came over
    // from before, but not extra income) minus this term's purchases.
    const double carryAmount = std::max(
        0.0, budget.getSpendableAmount() - budget.extraSpendable() - budget.getTotalExpenses());
    const int termDays =
        std::max(1, static_cast<int>(budget.getStartDate().daysTo(budget.getNextTransferDate())));
    const QDate newStart = budget.getNextTransferDate();
    const QDate newNextTransfer = newStart.addDays(termDays);
    const double received = budget.getReceivedAmount();
    const double savingsAmount = budget.getSavingsAmount();

    const TermError error = budget.setTerm(received, savingsAmount, newStart, newNextTransfer);
    if (error != TermError::None) {
        result.error = toSaveError(error);
        return result;
    }
    budget.setCarryOver(carryOver);
    budget.setCarriedOver(carryOver ? carryAmount : 0.0);
    if (!repository.saveTerm(budget)) {
        budget = before;  // keep the screen and the database telling the same story
        result.error = TermSaveError::SaveFailed;
        result.saveError = repository.lastError();
        return result;
    }
    result.ok = true;
    result.currentTermEnd = before.getNextTransferDate().addDays(-1);
    result.nextTransferDate = before.getNextTransferDate();
    result.newStartDate = budget.getStartDate();
    result.newNextTransferDate = budget.getNextTransferDate();
    result.receivedAmount = budget.getReceivedAmount();
    result.savingsAmount = budget.getSavingsAmount();
    result.carriedAmount = budget.getCarriedOver();
    result.spendableAmount = budget.getSpendableAmount();
    return result;
}

std::vector<TermSummary> TermController::pastTerms() {
    return repository.loadTerms();
}
