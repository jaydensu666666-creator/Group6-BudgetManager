#ifndef QUICK_ADD_VIEW_H
#define QUICK_ADD_VIEW_H
#include <QWidget>
#include "QuickAddController.h"
class QVBoxLayout; class QLabel; class QPushButton;
class QuickAddView : public QWidget {
    Q_OBJECT
public:
    explicit QuickAddView(QuickAddController& controller);
    void refresh();
signals:
    void changed();
private:
    QuickAddController& controller;
    QVBoxLayout* choicesLayout;
    QLabel* message;
    QPushButton* undoButton;
};
#endif
