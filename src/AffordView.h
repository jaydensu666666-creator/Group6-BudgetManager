#ifndef AFFORD_VIEW_H
#define AFFORD_VIEW_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class AffordController;

// "Can I afford it?" page: type a price before buying and see what it would do to
// the money left, this week's amount and whether the money still lasts until the
// next transfer. The page writes every sentence the user reads.
class AffordView : public QWidget {
    Q_OBJECT
public:
    explicit AffordView(AffordController& controller, QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void check();

private:
    AffordController& controller;
    QLineEdit* priceInput;
    QLabel* messageLabel;
    QLabel* moneyLeftLabel;
    QLabel* weekLabel;
    QLabel* paceLabel;
};

#endif
