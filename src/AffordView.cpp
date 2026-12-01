#include "AffordView.h"

#include <QDate>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "AffordController.h"
#include "Money.h"
#include "ViewStyle.h"

namespace {

QString messageFor(const AffordResult& result) {
    switch (result.error) {
    case AffordError::None:
        return QString();
    case AffordError::NoTerm:
        return "Set up your term first on the Term setup tab.";
    case AffordError::BadText:
        return "Enter the price as a number, like 24.99.";
    case AffordError::NotPositive:
        return "Enter a price greater than $0.";
    case AffordError::AmountTooLarge:
        return "That price is too large. Enter up to " + Money::format(Money::MAX_AMOUNT) + ".";
    }
    return QString();
}

}  // namespace

AffordView::AffordView(AffordController& controller, QWidget* parent)
    : QWidget(parent), controller(controller) {
    QLabel* title = new QLabel("Can I afford it?");
    title->setStyleSheet("font-size: 18px; font-weight: bold;");
    QLabel* hint = new QLabel("Type a price before you buy. Nothing is recorded.");
    hint->setStyleSheet("color: " + ViewStyle::MUTED_COLOR + ";");

    priceInput = new QLineEdit;
    priceInput->setObjectName("affordPriceInput");
    priceInput->setPlaceholderText("24.99");
    priceInput->setMaxLength(ViewStyle::MONEY_TEXT_MAX_LENGTH);

    QPushButton* checkButton = new QPushButton("Check");
    checkButton->setObjectName("affordCheckButton");
    connect(checkButton, &QPushButton::clicked, this, &AffordView::check);
    connect(priceInput, &QLineEdit::returnPressed, this, &AffordView::check);

    QFormLayout* form = new QFormLayout;
    form->addRow("Price ($)", priceInput);

    messageLabel = new QLabel;
    messageLabel->setObjectName("affordMessage");
    messageLabel->setWordWrap(true);

    moneyLeftLabel = new QLabel;
    moneyLeftLabel->setObjectName("affordMoneyLeft");
    moneyLeftLabel->setWordWrap(true);
    weekLabel = new QLabel;
    weekLabel->setObjectName("affordWeek");
    weekLabel->setWordWrap(true);
    paceLabel = new QLabel;
    paceLabel->setObjectName("affordPace");
    paceLabel->setWordWrap(true);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addLayout(form);
    layout->addWidget(checkButton, 0, Qt::AlignLeft);
    layout->addWidget(messageLabel);
    layout->addSpacing(8);
    layout->addWidget(moneyLeftLabel);
    layout->addWidget(weekLabel);
    layout->addWidget(paceLabel);
    layout->addStretch();

    checkButton->setDefault(true);
    refresh();
}

void AffordView::refresh() {
    // A different term means the last answer is about the old numbers.
    messageLabel->clear();
    moneyLeftLabel->clear();
    weekLabel->clear();
    paceLabel->clear();
}

void AffordView::check() {
    const AffordResult result = controller.check(priceInput->text(), QDate::currentDate());
    if (result.error != AffordError::None) {
        messageLabel->setStyleSheet(ViewStyle::messageStyle(false));
        messageLabel->setText(messageFor(result));
        moneyLeftLabel->clear();
        weekLabel->clear();
        paceLabel->clear();
        return;
    }
    messageLabel->clear();
    const AffordAnswer& answer = result.answer;

    const bool enough = answer.moneyLeftAfter >= 0.0;
    moneyLeftLabel->setText("After this purchase you would have " + Money::format(answer.moneyLeftAfter) +
                            " left to spend this term.");
    moneyLeftLabel->setStyleSheet(ViewStyle::messageStyle(enough));
    weekLabel->setText("That leaves " + Money::format(answer.leftThisWeekAfter) + " for this week.");

    if (answer.stillLasts) {
        paceLabel->setText("At your current pace, your money would still last until the next transfer.");
        paceLabel->setStyleSheet("color: " + ViewStyle::OK_COLOR + ";");
    } else {
        paceLabel->setText("At your current pace, this purchase would make the money run out before the next "
                           "transfer. To make it last, spend " +
                           Money::format(answer.perDayLessNeeded) + " less each day from now on.");
        paceLabel->setStyleSheet("color: " + ViewStyle::ERROR_COLOR + ";");
    }
}
