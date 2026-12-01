#ifndef TERM_SETUP_VIEW_H
#define TERM_SETUP_VIEW_H

#include <QWidget>

class QCheckBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class TermController;

// Term setup page: how much money came in, how much to set aside, and when
// the next transfer arrives. When a term is over it starts the next one in one
// step, lets the user carry over what was left, and lists the past terms.
class TermSetupView : public QWidget {
    Q_OBJECT
public:
    explicit TermSetupView(TermController& controller, QWidget* parent = nullptr);

public slots:
    void refresh();

signals:
    void changed();

private slots:
    void save();
    void startNextTerm();

private:
    TermController& controller;
    QLineEdit* receivedInput;
    QLineEdit* savingsInput;
    QDateEdit* startInput;
    QDateEdit* nextTransferInput;
    QPushButton* saveButton;
    QLabel* messageLabel;

    // Shown only while the current term is over.
    QWidget* nextTermPanel;
    QLabel* nextTermHint;
    QCheckBox* carryOverBox;
    QPushButton* startNextButton;

    QTableWidget* pastTermsTable;
    QLabel* pastTermsHeading;
};

#endif
