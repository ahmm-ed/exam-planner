#pragma once
#include "planner.hpp"
#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QScrollArea;
class QPushButton;
class QRadioButton;
class QStackedWidget;

class BatchDialog : public QDialog {
public:
    static constexpr int DeleteBatch = QDialog::Accepted + 1;
    static constexpr int maxStudents = 500;
    BatchDialog(const vector<Course>& catalogue, const vector<Batch>& batches,
                int index, QWidget *parent);
    const Batch& resultBatch() const { return draft; }
private:
    const vector<Course>& catalogue;
    const vector<Batch>& batches;
    const bool editing;
    Batch draft{};
    vector<Course> options;
    enum Step { Details, Electives };
    QStackedWidget *pages;
    array<QLabel*,2> steps;
    QComboBox *degree, *semester;
    QLineEdit *students;
    QScrollArea *core, *electives;
    vector<QWidget*> electiveCards;
    QWidget *electiveQuestion;
    QRadioButton *yes, *no;
    QLabel *message, *summary;
    QPushButton *apply, *back;
    void populate();
    void refreshSelection();
    void validateAndApply();
};
