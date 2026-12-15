#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "planner.hpp"
#include <QMainWindow>

class QCheckBox;
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;
    // Project data
    vector<Course> courses;
    vector<Batch> batches;
    vector<Classroom> classrooms;
    vector<Invigilator> invigilators;

    // Course GUI functions
    void populateDegrees();
    void populateSemesters();
    void displayCourses();
    bool dirty = false;
    bool needsRegeneration = false;
    void closeEvent(QCloseEvent *event) override;
    Schedule schedule;
    vector<QCheckBox*> filters;
    set<pair<string,string>> hiddenElectives;
    void filterElectives();
    void editBatch(int index = -1, bool electivesFirst = false);
    void removeBatch(int index);
    void displaySelectedBatches(bool changed = false);
    void updateDashboard();
    void saveSelectedBatches();
    void loadSelectedBatches();
    void initializePlanner();
    void invalidateSchedule();
    void generate();
    void displaySchedule();
    void exportICS();
    void settings(bool save);
    bool validTimes() const;
    QStringList sessionTimes(const Exam &exam) const;
    bool visibleExam(const Exam &exam) const;
};
#endif
