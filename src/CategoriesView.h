#ifndef CATEGORIES_VIEW_H
#define CATEGORIES_VIEW_H

#include <QWidget>

#include "CategoryController.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class CategoriesView : public QWidget {
    Q_OBJECT
public:
    explicit CategoriesView(CategoryController& controller, QWidget* parent = nullptr);
    void refresh();

signals:
    void changed();

private:
    CategoryController& controller;
    std::vector<CategorySpending> rows;
    int displayedBudgetId = 0;
    QTableWidget* table;
    QComboBox* categoryInput;
    QLineEdit* limitInput;
    QPushButton* saveButton;
    QPushButton* removeButton;
    QPushButton* renameCategoryButton;
    QPushButton* deleteCategoryButton;
    QLabel* message;

    void showSelectedLimit();
    void editCategory(bool rename);
    void deleteCategory();
    void showCategoryResult(CategoryEditResult result, const QString& successMessage);
    void showResult(CategoryLimitResult result, const QString& successMessage);
};

#endif
