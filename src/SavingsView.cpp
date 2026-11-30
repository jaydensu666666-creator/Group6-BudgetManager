#include "SavingsView.h"

#include <QDateEdit>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>

#include "Money.h"
#include "ViewStyle.h"

namespace {
QLabel* feedbackLabel() {
    auto label = new QLabel;
    label->setWordWrap(true);
    label->hide();
    return label;
}
QGroupBox* summaryCard(const QString& title, QLabel*& value) {
    auto card = new QGroupBox(title);
    auto layout = new QVBoxLayout(card);
    value = new QLabel;
    value->setStyleSheet("font-size: 25px; font-weight: 600;");
    layout->addWidget(value);
    return card;
}
}

// Author: Zhaorong Chen. Keep the balance, goal and income actions distinct.
SavingsView::SavingsView(SavingsController& controller) : controller(controller) {
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);
    auto content = new QWidget;
    auto layout = new QVBoxLayout(content);
    layout->setSpacing(14);
    scroll->setWidget(content);

    auto heading = new QLabel("Income & savings");
    heading->setStyleSheet("font-size: 20px; font-weight: bold;");
    layout->addWidget(heading);
    auto cards = new QHBoxLayout;
    cards->addWidget(summaryCard("Left to spend this term", balance));
    cards->addWidget(summaryCard("Total saved across terms", savedTotal));
    layout->addLayout(cards);

    auto goalBox = new QGroupBox("Savings goal");
    auto goalLayout = new QVBoxLayout(goalBox);
    progress = new QLabel;
    progress->setWordWrap(true);
    goalLayout->addWidget(progress);
    progressBar = new QProgressBar;
    progressBar->setRange(0, 100);
    progressBar->setObjectName("savingsProgress");
    goalLayout->addWidget(progressBar);
    auto goalRow = new QHBoxLayout;
    target = new QLineEdit;
    target->setObjectName("goalAmount");
    target->setPlaceholderText("Target amount ($)");
    target->setMaxLength(ViewStyle::MONEY_TEXT_MAX_LENGTH);
    target->setAccessibleName("Savings goal amount in dollars");
    auto goal = new QPushButton("Update goal");
    auto clearGoal = new QPushButton("Clear goal");
    goalRow->addWidget(target, 1);
    goalRow->addWidget(goal);
    goalRow->addWidget(clearGoal);
    goalLayout->addLayout(goalRow);
    goalMessage = feedbackLabel();
    goalLayout->addWidget(goalMessage);
    layout->addWidget(goalBox);

    auto incomeBox = new QGroupBox("Record extra income");
    auto incomeLayout = new QVBoxLayout(incomeBox);
    auto form = new QFormLayout;
    amount = new QLineEdit;
    amount->setObjectName("incomeAmount");
    amount->setPlaceholderText("e.g. 50.00");
    amount->setMaxLength(ViewStyle::MONEY_TEXT_MAX_LENGTH);
    date = new QDateEdit(QDate::currentDate());
    date->setObjectName("incomeDate");
    date->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    date->setCalendarPopup(true);
    date->setDisplayFormat(ViewStyle::DATE_FORMAT);
    note = new QLineEdit;
    note->setObjectName("incomeNote");
    note->setPlaceholderText("Optional, e.g. birthday gift");
    note->setMaxLength(Budget::MAX_DESCRIPTION_LENGTH);
    form->addRow("Amount ($)", amount);
    form->addRow("Received on", date);
    form->addRow("Note", note);
    incomeLayout->addLayout(form);
    auto purpose = new QHBoxLayout;
    auto spend = new QRadioButton("Available to spend");
    saved = new QRadioButton("Add to savings");
    saved->setObjectName("saveIncome");
    spend->setChecked(true);
    purpose->addWidget(spend);
    purpose->addWidget(saved);
    purpose->addStretch();
    incomeLayout->addLayout(purpose);
    auto explanation = new QLabel;
    explanation->setWordWrap(true);
    explanation->setStyleSheet("color: " + ViewStyle::MUTED_COLOR + ";");
    incomeLayout->addWidget(explanation);
    auto updatePurpose = [this, explanation] {
        explanation->setText(saved->isChecked()
            ? "This increases your saved total. Your spending balance stays the same."
            : "This increases the money you can spend this term.");
    };
    connect(saved, &QRadioButton::toggled, this, updatePurpose);
    updatePurpose();
    auto add = new QPushButton("Record income");
    add->setObjectName("recordIncome");
    add->setMinimumHeight(34);
    incomeLayout->addWidget(add);
    incomeMessage = feedbackLabel();
    incomeLayout->addWidget(incomeMessage);
    layout->addWidget(incomeBox);

    auto historyBox = new QGroupBox("Income this term");
    auto historyLayout = new QVBoxLayout(historyBox);
    history = new QTreeWidget;
    history->setColumnCount(4);
    history->setHeaderLabels({"Date", "Note", "Amount", "Use"});
    history->setRootIsDecorated(false);
    history->setAlternatingRowColors(true);
    history->setMinimumHeight(150);
    history->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    history->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    historyLayout->addWidget(history);
    layout->addWidget(historyBox);

    connect(add, &QPushButton::clicked, this, [this] {
        double recorded = 0;
        Money::parse(amount->text(), recorded);
        const bool toSavings = saved->isChecked();
        auto result = this->controller.addIncome(amount->text(), date->date(), note->text(), toSavings);
        if (result == SavingsResult::Success) {
            amount->clear();
            note->clear();
            emit changed();
        }
        showResult(result, incomeMessage, Money::format(recorded) +
            (toSavings ? " added to savings." : " added to your spending money."));
    });
    auto saveGoal = [this] {
        auto result = this->controller.setGoal(target->text());
        if (result == SavingsResult::Success) {
            target->setModified(false);
            emit changed();
        }
        showResult(result, goalMessage, "Savings goal updated.");
    };
    connect(goal, &QPushButton::clicked, this, saveGoal);
    connect(target, &QLineEdit::returnPressed, this, saveGoal);
    connect(clearGoal, &QPushButton::clicked, this, [this] {
        auto result = this->controller.setGoal("0");
        if (result == SavingsResult::Success) {
            target->clear();
            target->setModified(false);
            emit changed();
        }
        showResult(result, goalMessage, "Savings goal cleared. Your saved money is unchanged.");
    });
    refresh();
}

void SavingsView::showResult(SavingsResult result, QLabel* label, const QString& success) {
    QString text;
    switch (result) {
    case SavingsResult::Success: text = success; break;
    case SavingsResult::NoTerm: text = "Set up your term first on the Term setup tab."; break;
    case SavingsResult::InvalidAmount:
        text = label == incomeMessage
            ? "Enter an income amount from $0.01 to $1,000,000."
            : "Enter a goal amount from $0 to $1,000,000.";
        break;
    case SavingsResult::InvalidDate: text = "Choose a date within this term, before your next transfer."; break;
    case SavingsResult::DescriptionTooLong: text = "Keep the note to 100 characters or fewer."; break;
    case SavingsResult::SaveFailed: text = "Could not save. Nothing was changed. Please try again."; break;
    }
    label->setText(text);
    label->setStyleSheet(ViewStyle::messageStyle(result == SavingsResult::Success));
    label->show();
}

void SavingsView::refresh() {
    const auto& budget = controller.snapshot();
    balance->setText(budget.hasTerm() ? Money::format(budget.getRemainingBudget()) : "--");
    balance->setStyleSheet("font-size: 25px; font-weight: 600; " + ViewStyle::messageStyle(budget.getRemainingBudget() >= 0));
    savedTotal->setText(Money::format(budget.totalSaved()));
    const double goal = budget.goal.target;
    const double total = budget.totalSaved();
    if (goal <= 0) {
        progress->setText("No goal set. Choose a target to track your progress.");
        progressBar->hide();
    } else {
        progress->setText(budget.goal.missing(total) == 0
            ? "Goal reached: " + Money::format(total) + " saved toward " + Money::format(goal) + "."
            : Money::format(total) + " of " + Money::format(goal) + " saved. " + Money::format(budget.goal.missing(total)) + " to go.");
        progressBar->setValue(static_cast<int>(std::min(100.0, total / goal * 100.0)));
        progressBar->show();
    }
    if (!target->hasFocus() && !target->isModified()) {
        target->setText(goal > 0 ? QString::number(goal, 'f', 2) : QString());
    }
    if (budget.hasTerm() && (!incomeDateInitialized || displayedTerm != budget.getTermKey())) {
        date->setDate(budget.suggestedExpenseDate(QDate::currentDate()));
        incomeDateInitialized = true;
        displayedTerm = budget.getTermKey();
        incomeMessage->hide();
    }
    history->clear();
    for (auto it = budget.getIncomes().rbegin(); it != budget.getIncomes().rend(); ++it) {
        if (it->termKey != budget.getTermKey()) continue;
        auto row = new QTreeWidgetItem(history, {
            QLocale(QLocale::English).toString(it->date, "MMM d, yyyy"),
            it->description.isEmpty() ? "—" : it->description,
            Money::format(it->amount), it->saved ? "Savings" : "Spending"});
        row->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
    }
    if (history->topLevelItemCount() == 0) {
        auto empty = new QTreeWidgetItem(history, {"No extra income recorded this term."});
        empty->setFirstColumnSpanned(true);
    }
}
