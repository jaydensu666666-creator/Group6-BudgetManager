#ifndef AFFORD_CONTROLLER_H
#define AFFORD_CONTROLLER_H

#include <QDate>
#include <QString>

#include "Budget.h"

// Why the "Can I afford it?" check could not answer. The view writes the sentence
// the user reads (M2 feedback: controllers do not build text).
enum class AffordError {
    None,
    NoTerm,       // the term has not been set up yet
    BadText,      // the typed price is not money
    NotPositive,  // money, but not above zero
    AmountTooLarge,
};

struct AffordResult {
    AffordError error = AffordError::None;
    AffordAnswer answer;
};

// Feature: "Can I afford it?" (final project plan, Tianbin's second feature).
// Reads a price the user is thinking about before buying and asks the Budget what
// it would do to the money left, this week's amount and the pace. Changes nothing.
class AffordController {
public:
    explicit AffordController(const Budget& budget);

    AffordResult check(const QString& priceText, const QDate& today) const;

private:
    const Budget& budget;
};

#endif
