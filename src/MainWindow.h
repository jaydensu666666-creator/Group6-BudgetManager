#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QWidget>

class QTabWidget;
class AffordController;
class AffordView;
class CategoriesView;
class CategoryController;
class ExpenseController;
class ExpensesView;
class SavingsView;
class QuickAddView;
class SavingsController;
class QuickAddController;
class StatusController;
class StatusView;
class TermController;
class TermSetupView;

// The app window: a title at the top and one tab per page. When any page
// changes data, every page redraws so the numbers always agree.
class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow(TermController& termController, ExpenseController& expenseController,
               StatusController& statusController, SavingsController& savingsController,
               QuickAddController& quickController, CategoryController& categoryController,
               AffordController& affordController, bool hasTerm, QWidget* parent = nullptr);

private slots:
    void refreshAll();

private:
    QTabWidget* tabs;
    StatusView* statusView;
    ExpensesView* expensesView;
    TermSetupView* termSetupView;
    CategoriesView* categoriesView;
    SavingsView* extraMoneyView;
    QuickAddView* quickAddView;
    AffordView* affordView;
};

#endif
