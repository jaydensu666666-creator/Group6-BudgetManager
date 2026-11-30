#ifndef SAVINGS_GOAL_H
#define SAVINGS_GOAL_H
#include <algorithm>
#include <cmath>
#include "Money.h"
// Author: Zhaorong Chen. Progress is calculated, never stored.
class SavingsGoal {
public:
    double target = 0;
    bool setTarget(double amount) {
        if (!std::isfinite(amount) || amount < 0 || amount > Money::MAX_AMOUNT) return false;
        target = Money::roundToCents(amount);
        return true;
    }
    double missing(double saved) const { return Money::roundToCents(std::max(0.0, target - saved)); }
};
#endif
