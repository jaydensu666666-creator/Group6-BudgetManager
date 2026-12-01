#include "TermSetupView.h"

#include <QCheckBox>
#include <QDate>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "BudgetRepository.h"
#include "Money.h"
#include "TermController.h"
#include "ViewStyle.h"

namespace {

enum PastColumn { PAST_START, PAST_END, PAST_RECEIVED, PAST_SPENT, PAST_LEFT, PAST_COLUMNS };

QDateEdit* makeDateInput(const QString& objectName) {
    QDateEdit* input = new QDateEdit;
    input->setObjectName(objectName);
    input->setCalendarPopup(true);
    // Show English month names even on a machine with a Chinese (or any other)
    // system locale, so the dates read the same as the dates in every table.
    input->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    input->setDisplayFormat(ViewStyle::DATE_FORMAT);
    return input;
}

QLineEdit* makeMoneyInput(const QString& objectName, const QString& placeholder) {
    // No input validator: it would silently drop "-" or "$". The controller
    // reads the text and explains what is wrong instead.
    QLineEdit* input = new QLineEdit;
    input->setObjectName(objectName);
    input->setPlaceholderText(placeholder);
    input->setMaxLength(ViewStyle::MONEY_TEXT_MAX_LENGTH);
    return input;
}

QString shortDate(const QDate& date) {
    return QLocale(QLocale::English).toString(date, "MMM d, yyyy");
}

// The page writes every sentence the user reads; the controller only says what
// happened (M2 feedback: messages do not belong in the controllers).
QString messageFor(const TermSaveResult& result) {
    if (result.ok) {
        if (result.startedNewTerm) {
            return "New term started. You can spend " + Money::format(result.spendableAmount) +
                   " this term. Last term's expenses are kept but no longer listed.";
        }
        return "Term saved. You can spend " + Money::format(result.spendableAmount) + " this term, and " +
               Money::format(result.remainingAmount) + " of it is left.";
    }
    switch (result.error) {
    case TermSaveError::NoTerm:
        return "Set up your term first.";
    case TermSaveError::BadReceivedText:
        return "Enter how much money you received, like 1500 or 1500.00.";
    case TermSaveError::BadSavingsText:
        return "Enter the amount to set aside as a number, like 200.";
    case TermSaveError::TransferNotArrived:
        return "Your current term runs until " + shortDate(result.currentTermEnd) +
               ". You can start the next term once your transfer arrives on " +
               shortDate(result.nextTransferDate) + ".";
    case TermSaveError::ReceivedNotPositive:
        return "Enter how much money you received, more than $0.";
    case TermSaveError::AmountTooLarge:
        return "That amount is too large. Enter up to " + Money::format(Money::MAX_AMOUNT) + ".";
    case TermSaveError::SavingsNegative:
        return "The amount to set aside can't be negative. Enter 0 if you don't want to save.";
    case TermSaveError::SavingsMoreThanReceived:
        return "You can't set aside more than the money you received.";
    case TermSaveError::MissingDate:
        return "Pick both a start date and a next transfer date.";
    case TermSaveError::TransferNotAfterStart:
        return "The next transfer has to come after the start date.";
    case TermSaveError::ExpensesOutsideTerm:
        return "Some of this term's expenses would fall outside these dates. Edit or remove them first. "
               "If your next transfer came early, first set Next transfer arrives to the new start date "
               "and save, then enter the new term.";
    case TermSaveError::IncomeOutsideTerm:
        return "Some of this term's extra income would fall outside these dates. Remove or change it first.";
    case TermSaveError::SaveFailed:
        return "Couldn't save your term: " + result.saveError;
    case TermSaveError::None:
        break;
    }
    return QString();
}

QString messageFor(const NextTermResult& result) {
    if (result.ok) {
        QString text = "New term started: " + shortDate(result.newStartDate) + " to " +
                       shortDate(result.newNextTransferDate.addDays(-1)) + ". You can spend " +
                       Money::format(result.spendableAmount) + " this term.";
        if (result.carriedAmount > 0.0) {
            text += " " + Money::format(result.carriedAmount) + " came over from last term.";
        } else {
            text += " Last term's leftover was not carried over.";
        }
        return text;
    }
    return messageFor(TermSaveResult{false, false, result.error, result.currentTermEnd,
                                     result.nextTransferDate, 0.0, 0.0, result.saveError});
}

}  // namespace

TermSetupView::TermSetupView(TermController& controller, QWidget* parent)
    : QWidget(parent), controller(controller) {
    receivedInput = makeMoneyInput("receivedInput", "1500.00");
    savingsInput = makeMoneyInput("savingsInput", "0");
    startInput = makeDateInput("startInput");
    nextTransferInput = makeDateInput("nextTransferInput");

    QLabel* savingsHint = new QLabel("Money you set aside is not counted as money to spend.");
    savingsHint->setStyleSheet("color: " + ViewStyle::MUTED_COLOR + ";");

    QFormLayout* form = new QFormLayout;
    form->addRow("Money you received ($)", receivedInput);
    form->addRow("Set aside for saving ($)", savingsInput);
    form->addRow("", savingsHint);
    form->addRow("Term starts", startInput);
    form->addRow("Next transfer arrives", nextTransferInput);

    saveButton = new QPushButton("Save term");
    saveButton->setObjectName("saveTermButton");
    saveButton->setDefault(true);

    // Starting the next term in one step (final project plan).
    nextTermHint = new QLabel;
    nextTermHint->setWordWrap(true);
    carryOverBox = new QCheckBox("Carry over what is left");
    startNextButton = new QPushButton("Start next term");
    startNextButton->setObjectName("startNextTermButton");
    nextTermPanel = new QWidget;
    QVBoxLayout* nextTermLayout = new QVBoxLayout(nextTermPanel);
    nextTermLayout->setContentsMargins(0, 8, 0, 0);
    nextTermLayout->addWidget(nextTermHint);
    nextTermLayout->addWidget(carryOverBox);
    nextTermLayout->addWidget(startNextButton, 0, Qt::AlignLeft);
    nextTermPanel->setVisible(false);

    messageLabel = new QLabel;
    messageLabel->setObjectName("termMessage");
    messageLabel->setWordWrap(true);

    // The past terms list, newest first (final project plan).
    pastTermsHeading = new QLabel("Past terms");
    pastTermsHeading->setStyleSheet("font-weight: bold;");
    pastTermsHeading->setVisible(false);
    pastTermsTable = new QTableWidget(0, PAST_COLUMNS);
    pastTermsTable->setObjectName("pastTermsTable");
    pastTermsTable->setHorizontalHeaderLabels({"Start", "End", "Received", "Spent", "Left"});
    pastTermsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    pastTermsTable->verticalHeader()->setVisible(false);
    pastTermsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    pastTermsTable->setSelectionMode(QAbstractItemView::NoSelection);
    pastTermsTable->setVisible(false);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(saveButton, 0, Qt::AlignLeft);
    layout->addWidget(nextTermPanel);
    layout->addWidget(messageLabel);
    layout->addSpacing(10);
    layout->addWidget(pastTermsHeading);
    layout->addWidget(pastTermsTable);
    layout->addStretch();

    connect(saveButton, &QPushButton::clicked, this, &TermSetupView::save);
    connect(startNextButton, &QPushButton::clicked, this, &TermSetupView::startNextTerm);
    refresh();
}

void TermSetupView::refresh() {
    const TermInfo term = controller.currentTerm(QDate::currentDate());
    nextTermPanel->setVisible(term.termOver);
    if (term.termOver) {
        nextTermHint->setText("Your next transfer arrived on " + shortDate(term.nextTransferDate) +
                              ". Start the new term with the same money received and the same amount set aside.");
        carryOverBox->setText("Carry over the " + Money::format(term.remainingAmount) +
                              " that is left from last term");
        carryOverBox->setChecked(term.remainingAmount > 0.0);
        carryOverBox->setEnabled(term.remainingAmount > 0.0);
        // The next term starts when the transfer arrived; the money is new, so the
        // form starts empty and the button does the whole step.
        receivedInput->clear();
        savingsInput->clear();
        startInput->setDate(term.nextTransferDate);
        nextTransferInput->setDate(term.nextTransferDate.addMonths(1));
    } else if (!term.hasTerm) {
        // Suggest a one-month term; the student changes the dates to match their transfer.
        const QDate today = QDate::currentDate();
        startInput->setDate(today);
        nextTransferInput->setDate(today.addMonths(1));
    } else {
        receivedInput->setText(QString::number(term.receivedAmount, 'f', 2));
        savingsInput->setText(QString::number(term.savingsAmount, 'f', 2));
        startInput->setDate(term.startDate);
        nextTransferInput->setDate(term.nextTransferDate);
    }

    // Past terms: every saved term, newest first. The current one is in the form.
    const std::vector<TermSummary> terms = controller.pastTerms();
    pastTermsHeading->setVisible(!terms.empty());
    pastTermsTable->setVisible(!terms.empty());
    pastTermsTable->setRowCount(static_cast<int>(terms.size()));
    const QLocale english(QLocale::English);
    for (int row = 0; row < static_cast<int>(terms.size()); ++row) {
        const TermSummary& saved = terms[row];
        const QString start = english.toString(saved.startDate, ViewStyle::DATE_FORMAT);
        const QString end = english.toString(saved.nextTransferDate.addDays(-1), ViewStyle::DATE_FORMAT);
        pastTermsTable->setItem(row, PAST_START, new QTableWidgetItem(start));
        pastTermsTable->setItem(row, PAST_END, new QTableWidgetItem(end));
        pastTermsTable->setItem(row, PAST_RECEIVED, new QTableWidgetItem(Money::format(saved.receivedAmount)));
        pastTermsTable->setItem(row, PAST_SPENT, new QTableWidgetItem(Money::format(saved.spent)));
        pastTermsTable->setItem(row, PAST_LEFT, new QTableWidgetItem(Money::format(saved.left)));
    }
}

void TermSetupView::save() {
    const TermSaveResult result = controller.saveTerm(receivedInput->text(), savingsInput->text(),
                                                      startInput->date(), nextTransferInput->date());
    messageLabel->setStyleSheet(ViewStyle::messageStyle(result.ok));
    messageLabel->setText(messageFor(result));
    if (result.ok) {
        emit changed();
    }
}

void TermSetupView::startNextTerm() {
    const NextTermResult result = controller.startNextTerm(carryOverBox->isChecked(), QDate::currentDate());
    messageLabel->setStyleSheet(ViewStyle::messageStyle(result.ok));
    messageLabel->setText(messageFor(result));
    if (result.ok) {
        emit changed();
    }
}
