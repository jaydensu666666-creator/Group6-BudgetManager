#ifndef QUICK_ADD_VIEW_H
#define QUICK_ADD_VIEW_H
#include <QWidget>
#include "QuickAddController.h"
class QVBoxLayout; class QLabel; class QPushButton;
class CategoryController;
class QuickAddView : public QWidget {
    Q_OBJECT
public:
    QuickAddView(QuickAddController& controller, const CategoryController& categories);
    void refresh();
signals:
    void changed();
private:
    QuickAddController& controller;
    const CategoryController& categories;
    QVBoxLayout* choicesLayout;
    QLabel* message;
    QPushButton* undoButton;
};
#endif
