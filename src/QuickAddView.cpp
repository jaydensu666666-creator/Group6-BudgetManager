#include "QuickAddView.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "CategoryController.h"
#include "Money.h"
#include "ViewStyle.h"

namespace {
QString quickAddError(const ExpenseActionResult& result) {
    switch (result.error) {
    case ExpenseActionError::SaveFailed: return "Couldn't save: " + result.saveError;
    case ExpenseActionError::NoTerm: return "Set up a term first.";
    case ExpenseActionError::InvalidDate: return "Choose a valid purchase date.";
    case ExpenseActionError::BeforeTermStart: return "This date is before the term starts.";
    case ExpenseActionError::OnOrAfterNextTransfer: return "Start the next term before adding this purchase.";
    default: return QString();
    }
}
}

QuickAddView::QuickAddView(QuickAddController& controller, const CategoryController& categories)
    : controller(controller), categories(categories) {
    auto layout = new QVBoxLayout(this);
    layout->setSpacing(14);
    auto title = new QLabel("Quick add");
    title->setStyleSheet("font-size: 20px; font-weight: bold;");
    layout->addWidget(title);
    auto help = new QLabel("Record a regular purchase without typing it again.");
    help->setWordWrap(true);
    layout->addWidget(help);
    auto date = new QLabel("Each click adds one new expense for today.");
    date->setStyleSheet("color: " + ViewStyle::MUTED_COLOR + ";");
    layout->addWidget(date);
    choicesLayout = new QVBoxLayout;
    choicesLayout->setSpacing(10);
    layout->addLayout(choicesLayout);
    auto feedback = new QHBoxLayout;
    message = new QLabel;
    message->setWordWrap(true);
    feedback->addWidget(message, 1);
    undoButton = new QPushButton("Undo last quick add");
    undoButton->setObjectName("undoQuickAdd");
    feedback->addWidget(undoButton, 0, Qt::AlignTop);
    layout->addLayout(feedback);
    layout->addStretch();
    connect(undoButton, &QPushButton::clicked, this, [this] {
        auto result = this->controller.undo();
        message->setText(result.ok ? "Purchase removed. Your balance has been restored."
            : (quickAddError(result).isEmpty() ? "That quick add can no longer be undone." : quickAddError(result)));
        message->setStyleSheet(ViewStyle::messageStyle(result.ok));
        if (result.ok) emit changed();
    });
    refresh();
}

void QuickAddView::refresh() {
    while (auto item = choicesLayout->takeAt(0)) {
        if (item->widget()) {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }
    const auto choices = controller.choices();
    if (choices.empty()) {
        auto empty = new QLabel("No shortcuts yet.\nRecord a purchase on Expenses first. Your most frequent purchases will appear here automatically.");
        empty->setWordWrap(true);
        empty->setStyleSheet("padding: 20px; background: #f1f3f5; border-radius: 6px;");
        choicesLayout->addWidget(empty);
    }
    for (const auto& item : choices) {
        const QString description = item.description.isEmpty() ? "Purchase" : item.description;
        auto button = new QPushButton("+ Record " + Money::format(item.amount) + "  ·  " + description + "  ·  " + categories.categoryName(item.categoryId));
        button->setMinimumHeight(48);
        button->setStyleSheet("text-align: left; padding-left: 14px; font-size: 15px;");
        button->setToolTip("Add one purchase for today: " + Money::format(item.amount) + " for " + description);
        choicesLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = item.id, description, amount = item.amount] {
            const auto result = controller.add(id, QDate::currentDate());
            message->setText(result.ok
                ? "Added " + Money::format(amount) + " for " + description + " today."
                : (quickAddError(result).isEmpty() ? "That shortcut is no longer available. Refresh the list." : quickAddError(result)));
            message->setStyleSheet(ViewStyle::messageStyle(result.ok));
            if (result.ok) emit changed();
        });
    }
    undoButton->setVisible(controller.canUndo());
}
