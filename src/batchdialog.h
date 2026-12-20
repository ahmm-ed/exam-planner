#pragma once
#include "planner.hpp"
#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTableWidget;

class BatchDialog : public QDialog {
public:
    static constexpr int DeleteBatch = QDialog::Accepted + 1;
    static constexpr int maxStudents = 500;
    BatchDialog(const vector<Course>& catalogue, const vector<Batch>& batches,
                int index, bool electivesFirst, QWidget *parent);
    const Batch& resultBatch() const { return draft; }
private:
    const vector<Course>& catalogue;
    const vector<Batch>& batches;
    const bool editing;
    Batch draft{};
    vector<Course> options;
    QTabWidget *tabs;
    QComboBox *degree, *semester;
    QSpinBox *students;
    QListWidget *core, *pairs;
    QTableWidget *available, *selected;
    QLabel *message, *summary, *matches, *selection;
    QLineEdit *search;
    QPushButton *apply, *pick;
    void populate();
    void refreshSelection();
    void filter();
    void buildPairs();
    void validateAndApply();
};
