#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHeaderView>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    courses = loadCourses();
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
    for (auto *child : findChildren<QAbstractButton *>())
        if (!child->isEnabled())
            child->setToolTip(tr("Preview only. This feature is not connected yet."));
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