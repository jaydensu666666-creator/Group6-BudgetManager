#ifndef INCOME_H
#define INCOME_H
#include <QDate>
#include <QString>
// Author: Zhaorong Chen. Extra money belongs to a stable term, not a date range.
struct Income {
    int id = 0;
    double amount = 0;
    QDate date;
    QString description;
    bool saved = false;
    QString termKey;
};
enum class SavingsError { None, NoTerm, InvalidAmount, InvalidDate, DescriptionTooLong, DuplicateId };
#endif
