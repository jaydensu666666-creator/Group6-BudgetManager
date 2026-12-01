#ifndef SAVINGS_VIEW_H
#define SAVINGS_VIEW_H

#include <QWidget>
#include "SavingsController.h"

class QLineEdit;
class QDateEdit;
class QRadioButton;
class QLabel;
class QTreeWidget;
class QProgressBar;

class SavingsView : public QWidget {
    Q_OBJECT
public:
    explicit SavingsView(SavingsController& controller);
    void refresh();
signals:
    void changed();
private:
    SavingsController& controller;
    QLineEdit *amount, *note, *target;
    QDateEdit* date;
    QRadioButton* saved;
    QLabel *balance, *savedTotal, *progress, *incomeMessage, *goalMessage;
    QProgressBar* progressBar;
    QTreeWidget* history;
    bool incomeDateInitialized = false;
    QString displayedTerm;
    void showResult(SavingsResult result, QLabel* label, const QString& success);
};
#endif
