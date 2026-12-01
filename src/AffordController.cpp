#include "AffordController.h"

#include <cmath>

#include "Money.h"

AffordController::AffordController(const Budget& budget) : budget(budget) {}

AffordResult AffordController::check(const QString& priceText, const QDate& today) const {
    AffordResult result;
    if (!budget.hasTerm()) {
        result.error = AffordError::NoTerm;
        return result;
    }
    double price = 0.0;
    if (!Money::parse(priceText, price)) {
        result.error = AffordError::BadText;
        return result;
    }
    if (!std::isfinite(price) || price <= 0.0) {
        result.error = AffordError::NotPositive;
        return result;
    }
    if (price > Money::MAX_AMOUNT) {
        result.error = AffordError::AmountTooLarge;
        return result;
    }
    result.answer = budget.checkAffordability(price, today);
    return result;
}
