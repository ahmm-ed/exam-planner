#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHeaderView>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    try {
        courses = loadCourses();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, tr("Course file error"), QString::fromStdString(error.what()));
    }
    populateBatchDegrees();
    populateBatchSemesters();
    connect(ui->batchDegree, &QComboBox::currentIndexChanged,
            this, &MainWindow::populateBatchSemesters);
    connect(ui->batchSemester, &QComboBox::currentIndexChanged,
            this, &MainWindow::showBatchCourses);

    populateDegrees();
    populateSemesters();
    displayCourses();
    connect(ui->degreeCombo,
        &QComboBox::currentIndexChanged,
        this,
        [this]()
{
    populateSemesters();
    displayCourses();
});

    connect(ui->semesterCombo,
        &QComboBox::currentIndexChanged,
        this,
        &MainWindow::displayCourses);

    connect(ui->courseSearch,
        &QLineEdit::textChanged,
        this,
        &MainWindow::displayCourses);
    ui->sidebar->setCurrentRow(0);
    ui->pages->setCurrentIndex(0);
    connect(ui->createBatchBtn, &QPushButton::clicked, this, [this] {
        ui->sidebar->setCurrentRow(2);
    });

    for (auto *table : findChildren<QTableWidget *>()) {
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->verticalHeader()->hide();
        table->setShowGrid(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
    }
    auto *emptyLayout = new QVBoxLayout(ui->batchSummary->viewport());
    auto *emptyLabel = new QLabel(tr("No batches selected. Create a batch to get started."));
    emptyLabel->setObjectName("emptyCaption");
    emptyLabel->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyLabel);
    connect(ui->batchSummary->model(), &QAbstractItemModel::rowsInserted, emptyLabel, &QLabel::hide);
    ui->startDate->setDate(QDate::currentDate());
    ui->endDate->setDate(QDate::currentDate().addDays(13));
    ui->examCalendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    ui->examCalendar->setFirstDayOfWeek(Qt::Monday);
    ui->examCalendar->setGridVisible(true);
}

MainWindow::~MainWindow()
{
    delete ui;
}
void MainWindow::populateDegrees()
{
    ui->degreeCombo->clear();

    ui->degreeCombo->addItem("All degrees");

    vector<string> degrees = getDegrees(courses);

    for (int i = 0; i < degrees.size(); i++)
    {
        ui->degreeCombo->addItem(
            QString::fromStdString(degrees[i])
        );
    }
}

void MainWindow::populateSemesters()
{
    ui->semesterCombo->clear();
    ui->semesterCombo->addItem("All semesters");

    string degree =
        ui->degreeCombo->currentText().toStdString();

    if (ui->degreeCombo->currentIndex() == 0)
        return;

    vector<int> semesters =
        getSemesters(courses, degree);

    for (int i = 0; i < semesters.size(); i++)
    {
        ui->semesterCombo->addItem(
            QString::number(semesters[i])
        );
    }
}
void MainWindow::displayCourses()
{
    ui->coursesTable->setRowCount(0);

    string degree =
        ui->degreeCombo->currentText().toStdString();

    int semester =
        ui->semesterCombo->currentText().toInt();

    QString search = ui->courseSearch->text();

    int totalCredits = 0;
    int row = 0;

    for (const Course& c : courses)
    {
        if (ui->degreeCombo->currentIndex() > 0
            && c.degree != degree)
            continue;

        if (ui->semesterCombo->currentIndex() > 0
            && c.semester != semester)
            continue;

        QString name = QString::fromStdString(c.name);
        QString code = QString::fromStdString(c.code);

        if (!name.contains(search, Qt::CaseInsensitive)
            && !code.contains(search, Qt::CaseInsensitive))
            continue;

        ui->coursesTable->insertRow(row);

        ui->coursesTable->setItem(
            row, 0, new QTableWidgetItem(code));

        ui->coursesTable->setItem(
            row, 1, new QTableWidgetItem(name));

        ui->coursesTable->setItem(
            row, 2, new QTableWidgetItem(
                QString::number(c.creditHours)));

        ui->coursesTable->setItem(
            row, 3, new QTableWidgetItem(
                QString::fromStdString(c.type)));

        totalCredits += c.creditHours;
        row++;
    }

    ui->totalCourses->setText(
        "Total courses: " + QString::number(row));

    ui->totalCredits->setText(
        "Credit hours: " + QString::number(totalCredits));
}

void MainWindow::populateBatchDegrees()
{
    ui->batchDegree->clear();
    ui->batchDegree->addItem(tr("Select degree"));
    for (const auto &degree : getDegrees(courses))
        ui->batchDegree->addItem(QString::fromStdString(degree));

    ui->batchDegree->setEnabled(ui->batchDegree->count() > 1);
}

void MainWindow::populateBatchSemesters()
{
    ui->batchSemester->clear();
    ui->batchSemester->addItem(tr("Select semester"));
    if (ui->batchDegree->currentIndex() > 0) {
        const auto degree = ui->batchDegree->currentText().toStdString();
        for (int semester : getSemesters(courses, degree))
            ui->batchSemester->addItem(QString::number(semester), semester);
    }
    ui->batchSemester->setEnabled(ui->batchSemester->count() > 1);
}

void MainWindow::showBatchCourses()
{
    ui->coreCoursesList->clear();
    ui->electivesList->clear();
    if (ui->batchDegree->currentIndex() <= 0 || ui->batchSemester->currentIndex() <= 0)
        return;

    const auto degree = ui->batchDegree->currentText().toStdString();
    const int semester = ui->batchSemester->currentData().toInt();
    for (const auto &course : courses) {
        if (course.degree != degree || course.semester != semester)
            continue;

        const QString label = tr("%1 - %2 (%3 CH)")
            .arg(QString::fromStdString(course.code), QString::fromStdString(course.name))
            .arg(course.creditHours);
        if (course.type == "Core") {
            ui->coreCoursesList->addItem(label);
        } else if (course.type == "Elective") {
            auto *item = new QListWidgetItem(label, ui->electivesList);
            item->setData(Qt::UserRole, QString::fromStdString(course.code));
            item->setCheckState(Qt::Unchecked);
        }
    }
}

