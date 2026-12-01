#include "CategoriesView.h"

#include <cmath>

#include <QColor>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Money.h"
#include "ViewStyle.h"

namespace {
enum Column { CATEGORY, SPENT, SHARE, LIMIT, COLUMN_COUNT };
}

CategoriesView::CategoriesView(CategoryController& controller, QWidget* parent)
    : QWidget(parent), controller(controller) {
    auto title = new QLabel("Spending this term");
    title->setStyleSheet("font-size: 18px; font-weight: bold;");

    table = new QTableWidget(0, COLUMN_COUNT);
    table->setHorizontalHeaderLabels({"Category", "Spent", "Share of spending", "Term limit"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(SHARE, QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);

    categoryInput = new QComboBox;
    for (const auto& category : controller.categories()) {
        categoryInput->addItem(category.name, category.id);
    }
    limitInput = new QLineEdit;
    limitInput->setPlaceholderText("Amount in dollars");
    saveButton = new QPushButton("Save limit");
    removeButton = new QPushButton("Remove limit");
    message = new QLabel;
    message->setWordWrap(true);

    auto limitControls = new QHBoxLayout;
    limitControls->addWidget(limitInput, 1);
    limitControls->addWidget(saveButton);
    limitControls->addWidget(removeButton);
    auto form = new QFormLayout;
    form->addRow("Category", categoryInput);
    form->addRow("Spending limit", limitControls);

    auto layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(table, 1);
    layout->addLayout(form);
    layout->addWidget(message);

    connect(categoryInput, &QComboBox::currentIndexChanged, this, [this] {
        message->clear();
        showSelectedLimit();
    });
    connect(saveButton, &QPushButton::clicked, this, [this] {
        showResult(this->controller.setLimit(categoryInput->currentData().toInt(), limitInput->text()),
                   "Spending limit saved.");
    });
    connect(limitInput, &QLineEdit::returnPressed, saveButton, &QPushButton::click);
    connect(removeButton, &QPushButton::clicked, this, [this] {
        showResult(this->controller.removeLimit(categoryInput->currentData().toInt()), "Spending limit removed.");
    });
    refresh();
}

void CategoriesView::refresh() {
    const int budgetId = controller.budgetId();
    if (displayedBudgetId != budgetId) {
        displayedBudgetId = budgetId;
        message->clear();
    }
    auto spending = budgetId ? controller.spending() : std::nullopt;
    rows = spending.value_or(std::vector<CategorySpending>());
    const bool canEdit = spending.has_value() && !rows.empty();
    table->setVisible(budgetId != 0);
    categoryInput->setEnabled(canEdit);
    limitInput->setEnabled(canEdit);
    saveButton->setEnabled(canEdit);
    if (!budgetId) {
        message->setStyleSheet(QString());
        message->setText("Set up a term to see spending and set limits.");
    } else if (!spending) {
        message->setStyleSheet(ViewStyle::messageStyle(false));
        message->setText("Couldn't load category spending: " + controller.lastError());
    }

    table->setRowCount(static_cast<int>(rows.size()));
    for (int index = 0; index < table->rowCount(); ++index) {
        const auto& row = rows[index];
        table->setItem(index, CATEGORY, new QTableWidgetItem(row.category.name));
        auto spent = new QTableWidgetItem(Money::format(row.total));
        spent->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(index, SPENT, spent);

        auto bar = new QProgressBar;
        bar->setRange(0, 1000);
        bar->setValue(static_cast<int>(std::lround(row.share * 1000)));
        bar->setTextVisible(false);
        bar->setAccessibleName(row.category.name + " share of spending");
        auto share = new QWidget;
        auto shareLayout = new QHBoxLayout(share);
        shareLayout->setContentsMargins(4, 0, 4, 0);
        shareLayout->addWidget(bar, 1);
        auto percentage = new QLabel(QString::number(row.share * 100.0, 'f', 1) + "%");
        percentage->setMinimumWidth(percentage->fontMetrics().horizontalAdvance("100.0%"));
        percentage->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        shareLayout->addWidget(percentage);
        table->setCellWidget(index, SHARE, share);

        auto limit = new QTableWidgetItem(row.limit ? Money::format(*row.limit) : "No limit");
        if (row.overspent > 0.0) {
            limit->setText(limit->text() + QString(" (%1 over)").arg(Money::format(row.overspent)));
            limit->setForeground(QColor(ViewStyle::ERROR_COLOR));
        }
        table->setItem(index, LIMIT, limit);
    }
    showSelectedLimit();
}

void CategoriesView::showSelectedLimit() {
    const int index = categoryInput->currentIndex();
    std::optional<double> limit;
    if (index >= 0 && index < static_cast<int>(rows.size())) {
        limit = rows[index].limit;
    }
    limitInput->setText(limit ? Money::format(*limit) : QString());
    removeButton->setEnabled(limit.has_value());
}

void CategoriesView::showResult(CategoryLimitResult result, const QString& successMessage) {
    message->setStyleSheet(ViewStyle::messageStyle(result == CategoryLimitResult::Saved));
    switch (result) {
    case CategoryLimitResult::Saved:
        refresh();
        message->setText(successMessage);
        break;
    case CategoryLimitResult::NoTerm:
        message->setText("Set up a term before setting a spending limit.");
        break;
    case CategoryLimitResult::InvalidAmount:
        message->setText("Enter an amount from $0.00 to " + Money::format(Money::MAX_AMOUNT) + ".");
        break;
    case CategoryLimitResult::SaveFailed:
        message->setText("Couldn't save the change: " + controller.lastError());
        break;
    }
}
