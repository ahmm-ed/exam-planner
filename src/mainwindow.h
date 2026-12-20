#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "resources.h"
#include <QMainWindow>

class QCheckBox;
class QTableWidget;
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr, const QString &resourceFile = {});
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;
    // Project data
    vector<Course> courses;
    vector<Batch> batches;
    Resources resources;
    QString resourcePath;
    void initializeResources();
    static void appendRow(QTableWidget *table, const QStringList &values);
    void refreshResources();
    void editResource(bool room, bool adding = false);
    void removeResource(bool room);
    bool applyResources(const Resources &edited, const QString &feedback);
    void resourceStatus(const QString &feedback = {});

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
    void updateAnalytics();
    void saveSelectedBatches();
    void loadSelectedBatches();
    void initializePlanner();
    void invalidateSchedule();
    void generate();
    void displaySchedule();
    void addExamCard(const Exam& exam);
    void fitExamCards();
    bool eventFilter(QObject *watched, QEvent *event) override;
    void exportICS();
    void settings(bool save);
    bool validTimes() const;
    QStringList sessionTimes(const Exam &exam) const;
    bool visibleExam(const Exam &exam) const;
};
#endif
