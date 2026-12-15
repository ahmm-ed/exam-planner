#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "planner.hpp"
#include <QMainWindow>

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
    void populateBatchDegrees();
    void populateBatchSemesters();
    void showBatchCourses();
};

// Batch management
void addBatch();
void removeBatch();
void displaySelectedBatches();

// Dashboard
void updateDashboard();

// Persistence
void saveSelectedBatches();
void loadSelectedBatches();
#endif // MAINWINDOW_H
