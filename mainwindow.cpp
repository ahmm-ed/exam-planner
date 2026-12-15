#include <QDialogButtonBox>
#include <QDialog>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextCharFormat>
#include <QCryptographicHash>
#include <algorithm>
#include <functional>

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
    initializePlanner();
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

namespace {
QString textOf(const string &s) { return QString::fromStdString(s); }

void appendRow(QTableWidget *table, const QStringList &values)
{
    int row = table->rowCount();
    table->insertRow(row);
    for (int i=0; i<values.size(); ++i)
        table->setItem(row,i,new QTableWidgetItem(values[i]));
}

QString documents() { return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation); }

bool writeFile(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit();
}
}

void MainWindow::initializePlanner()
{
    try {
        classrooms = loadClassrooms();
        invigilators = loadInvigilators();
        if (classrooms.empty() || invigilators.empty())
            throw runtime_error("Check data/classrooms.csv and data/invigilators.csv.");
    } catch (const std::exception &e) {
        QMessageBox::warning(this,tr("Resource file error"),textOf(e.what()));
    }
    for (const auto &room : classrooms)
        appendRow(ui->roomsTable,{textOf(room.roomID),QString::number(room.capacity)});
    for (const auto &person : invigilators)
        appendRow(ui->staffTable,{textOf(person.ID),textOf(person.name),QString::number(person.maxDuties),
                                  person.isAvailable ? tr("Available") : tr("Unavailable")});

    filters = {ui->filter1,ui->filter2,ui->filter3,ui->filter4,ui->filter5,ui->filter6};
    for (auto *filter : filters)
        connect(filter,&QCheckBox::toggled,this,&MainWindow::displaySchedule);
    settings(false);
    ui->selectedBatchesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(ui->selectedBatchesTable,&QTableWidget::itemSelectionChanged,this,[this]{
        const int row=ui->selectedBatchesTable->currentRow();
        const bool selected=row>=0 && row<int(batches.size()) && !ui->selectedBatchesTable->selectedItems().empty();
        ui->removeBatchBtn->setEnabled(selected);
        ui->editGroupsBtn->setEnabled(selected && !batches[row].groups.empty());
    });
    connect(ui->editGroupsBtn,&QPushButton::clicked,this,[this]{
        int row=ui->selectedBatchesTable->currentRow();
        if (row>=0 && row<int(batches.size()) && editEnrollment(batches[row]))
            invalidateSchedule();
    });
    connect(ui->filterElectivesBtn,&QPushButton::clicked,this,&MainWindow::filterElectives);
    connect(ui->selectedBatchesTable,&QTableWidget::currentCellChanged,this,[this](int row){
        ui->editGroupsBtn->setEnabled(row>=0 && row<int(batches.size()) && !batches[row].groups.empty());
    });
    connect(ui->batchSemester,&QComboBox::currentIndexChanged,this,&MainWindow::updateDashboard);
    connect(ui->addBatchBtn,&QPushButton::clicked,this,&MainWindow::addBatch);
    connect(ui->removeBatchBtn,&QPushButton::clicked,this,&MainWindow::removeBatch);
    connect(ui->saveBatchBtn,&QPushButton::clicked,this,&MainWindow::saveSelectedBatches);
    for (auto *button : {ui->loadBatchBtn,ui->loadBtn}) {
        button->setEnabled(true);
        connect(button,&QPushButton::clicked,this,&MainWindow::loadSelectedBatches);
    }
    ui->saveSettingsBtn->setEnabled(true);
    connect(ui->saveSettingsBtn,&QPushButton::clicked,this,[this]{settings(true);});
    connect(ui->generateBtn,&QPushButton::clicked,this,&MainWindow::generate);
    connect(ui->exportBtn,&QPushButton::clicked,this,&MainWindow::exportICS);
    connect(ui->examCalendar,&QCalendarWidget::selectionChanged,this,&MainWindow::displaySchedule);
    for (auto *date : {ui->startDate,ui->endDate})
        connect(date,&QDateEdit::dateChanged,this,&MainWindow::invalidateSchedule);
    for (auto *time : {ui->session9,ui->session12,ui->session14,ui->session17})
        connect(time,&QTimeEdit::timeChanged,this,&MainWindow::invalidateSchedule);
    for (auto *spin : {ui->gap1,ui->gap2,ui->gap3,ui->gap4,ui->dailyExams,ui->dailyDuties})
        connect(spin,&QSpinBox::valueChanged,this,&MainWindow::invalidateSchedule);
    for (auto *day : {ui->excludeSaturday,ui->excludeSunday})
        connect(day,&QCheckBox::toggled,this,&MainWindow::invalidateSchedule);
    displaySelectedBatches();
}

void MainWindow::addBatch()
{
    if (batches.size()>=maxBatches || ui->batchSemester->currentIndex()<=0) return;
    Batch b{};
    b.degree=ui->batchDegree->currentText().toStdString();
    b.semester=ui->batchSemester->currentData().toInt();
    b.studentCount=ui->studentCount->value();
    b.batchID=b.degree+"-"+to_string(b.semester);
    if (isDuplicateBatch(batches,b.degree,b.semester)) {
        QMessageBox::warning(this,tr("Duplicate batch"),tr("This batch is already selected."));
        return;
    }
    b.courses=getCourses(courses,b.degree,b.semester);
    const auto options=getElectives(courses,b.degree,b.semester);
    for (int i=0; i<ui->electivesList->count(); ++i)
        if (ui->electivesList->item(i)->checkState()==Qt::Checked)
            b.courses.push_back(options.at(i));
    if (b.courses.empty()) {
        QMessageBox::warning(this,tr("No courses"),tr("Select at least one course."));
        return;
    }
    for (const auto &c : b.courses)
        if (c.type=="Elective") b.groups[c.code].students=b.studentCount;
    if (!b.groups.empty() && !editEnrollment(b)) return;
    batches.push_back(b);
    ui->batchDegree->setCurrentIndex(0);
    displaySelectedBatches();
}

void MainWindow::removeBatch()
{
    int row=ui->selectedBatchesTable->currentRow();
    if (row<0 || row>=int(batches.size())) return;
    batches.erase(batches.begin()+row);
    displaySelectedBatches();
}

void MainWindow::displaySelectedBatches()
{
    for (auto *table : {ui->selectedBatchesTable,ui->batchSummary}) {
        table->setRowCount(0);
        for (const auto &b : batches) {
            int credits=0;
            for (const auto &c : b.courses) credits+=c.creditHours;
            appendRow(table,{textOf(b.degree),QString::number(b.semester),QString::number(b.studentCount),
                             QString::number(b.courses.size()),QString::number(credits)});
        }
    }
    ui->batchSummary->findChild<QLabel*>("emptyCaption")->setVisible(batches.empty());
    ui->removeBatchBtn->setEnabled(false);
    ui->editGroupsBtn->setEnabled(false);
    hiddenElectives.clear();
    ui->filterElectivesBtn->setEnabled(any_of(batches.begin(),batches.end(),
        [](const Batch &b){return !b.groups.empty();}));
    for (size_t i=0; i<filters.size(); ++i) {
        const QSignalBlocker guard(filters[i]);
        filters[i]->setVisible(i<batches.size());
        filters[i]->setChecked(i<batches.size());
        if (i<batches.size()) filters[i]->setText(textOf(batches[i].batchID));
    }
    updateDashboard();
    invalidateSchedule();
}

void MainWindow::updateDashboard()
{
    int count=0, available=0;
    for (const auto &b : batches) count+=int(b.courses.size());
    for (const auto &person : invigilators) available+=person.isAvailable && person.maxDuties>0;
    ui->batchValue->setNum(int(batches.size()));
    ui->courseValue->setNum(count);
    ui->roomValue->setNum(int(classrooms.size()));
    ui->invigilatorValue->setNum(available);
    ui->batchCount->setText(tr("%1 of %2 batches").arg(batches.size()).arg(maxBatches));
    ui->addBatchBtn->setEnabled(batches.size()<maxBatches && ui->batchSemester->currentIndex()>0);
    ui->saveBatchBtn->setEnabled(!batches.empty());
    ui->generateBtn->setEnabled(count && available && !classrooms.empty());
}

void MainWindow::saveSelectedBatches()
{
    QString path=QFileDialog::getSaveFileName(this,tr("Save batches"),documents()+"/batches.json","JSON (*.json)");
    if (path.isEmpty()) return;
    QJsonArray rows;
    for (const auto &b : batches) {
        QJsonArray selected;
        for (const auto &c : b.courses)
            if (c.type=="Elective") selected.append(textOf(c.code));
        QJsonObject groups;
        for (const auto &[code, group] : b.groups) {
            QJsonArray disjoint;
            for (const auto &other : group.disjoint) disjoint.append(textOf(other));
            groups.insert(textOf(code),QJsonObject{{"students",group.students},{"disjoint",disjoint}});
        }
        rows.append(QJsonObject{{"groups",groups},{"degree",textOf(b.degree)},{"semester",b.semester},
                                {"students",b.studentCount},{"electives",selected}});
    }
    if (!writeFile(path,QJsonDocument(rows).toJson()))
        QMessageBox::warning(this,tr("Save failed"),tr("Could not write the batch file."));
}

void MainWindow::loadSelectedBatches()
{
    const QString path=QFileDialog::getOpenFileName(this,tr("Load batches"),documents(),"JSON (*.json)");
    if (path.isEmpty()) return;
    QFile file(path);
    auto invalid=[this]{ QMessageBox::warning(this,tr("Load failed"),
        tr("Check the batch file and course catalogue. Current batches were kept.")); };
    if (!file.open(QIODevice::ReadOnly)) return invalid();
    const auto rows=QJsonDocument::fromJson(file.readAll()).array();
    if (rows.empty() || rows.size()>maxBatches) return invalid();
    vector<Batch> loaded;
    for (const auto &value : rows) {
        const auto row=value.toObject();
        Batch b{};
        b.degree=row["degree"].toString().toStdString();
        b.semester=row["semester"].toInt();
        b.studentCount=row["students"].toInt();
        b.batchID=b.degree+"-"+to_string(b.semester);
        if (isDuplicateBatch(loaded,b.degree,b.semester) || b.studentCount<1 ||
            b.studentCount>ui->studentCount->maximum() || !row["electives"].isArray()) return invalid();
        b.courses=getCourses(courses,b.degree,b.semester);
        auto options=getElectives(courses,b.degree,b.semester);
        for (const auto &code : row["electives"].toArray()) {
            auto it=find_if(options.begin(),options.end(),[&](const Course &c){
                return textOf(c.code)==code.toString();
            });
            if (it==options.end()) return invalid();
            b.courses.push_back(*it);
            options.erase(it);
        }
        if (b.courses.empty()) return invalid();
        // Legacy files only list codes. Assume all students until edited.
        for (const auto &c : b.courses)
            if (c.type=="Elective") b.groups[c.code].students=b.studentCount;
        if (row.contains("groups")) {
            if (!row["groups"].isObject()) return invalid();
            auto saved=row["groups"].toObject();
            if (saved.size()!=int(b.groups.size())) return invalid();
            for (auto &[code,group] : b.groups) {
                const auto entry=saved.value(textOf(code)).toObject();
                group.students=entry.value("students").toInt();
                if (!entry["disjoint"].isArray()) return invalid();
                for (const auto &v : entry["disjoint"].toArray()) {
                    if (!v.isString()) return invalid();
                    auto other=v.toString().toStdString();
                    group.disjoint.insert(other);
                }
            }
        }
        const auto error = enrollmentError(b.groups, b.studentCount);
        if (!error.empty()) {
            QMessageBox::warning(this, tr("Load failed"),
                tr("%1: %2\nCurrent batches were kept.").arg(textOf(b.batchID), textOf(error)));
            return;
        }
        loaded.push_back(b);
    }
    if (!batches.empty() && QMessageBox::question(this,tr("Load batches"),
        tr("Replace the current batches and clear the datesheet?"))!=QMessageBox::Yes) return;
    batches=std::move(loaded);
    displaySelectedBatches();
}

bool MainWindow::validTimes() const
{
    return ui->session9->time()<ui->session12->time() &&
           ui->session12->time()<=ui->session14->time() &&
           ui->session14->time()<ui->session17->time();
}

void MainWindow::settings(bool save)
{
    if (save && !validTimes()) {
        QMessageBox::warning(this,tr("Session times"),tr("Set two non-overlapping sessions in order."));
        return;
    }
    QSettings store("ExamPlanner","ExamPlanner");
    for (auto *time : {ui->session9,ui->session12,ui->session14,ui->session17}) {
        if (save) store.setValue(time->objectName(),time->time());
        else time->setTime(store.value(time->objectName(),time->time()).toTime());
    }
    for (auto *spin : {ui->gap1,ui->gap2,ui->gap3,ui->gap4,ui->dailyExams,ui->dailyDuties}) {
        if (save) store.setValue(spin->objectName(),spin->value());
        else spin->setValue(store.value(spin->objectName(),spin->value()).toInt());
    }
    for (auto *box : {ui->excludeSaturday,ui->excludeSunday}) {
        if (save) store.setValue(box->objectName(),box->isChecked());
        else box->setChecked(store.value(box->objectName(),box->isChecked()).toBool());
    }
    if (save) {
        store.sync();
        ui->settingsSubtitle->setText(store.status()==QSettings::NoError
            ? tr("Settings saved.") : tr("Could not save settings."));
    }
}

void MainWindow::invalidateSchedule()
{
    schedule.exams.clear();
    displaySchedule();
}

void MainWindow::generate()
{
    if (!validTimes()) {
        QMessageBox::warning(this,tr("Session times"),tr("Correct the session times in Settings."));
        return;
    }
    Rules rules{ui->startDate->date(),ui->endDate->date(),ui->excludeSaturday->isChecked(),
        ui->excludeSunday->isChecked(),ui->dailyExams->value(),ui->dailyDuties->value(),
        {0,ui->gap1->value(),ui->gap2->value(),ui->gap3->value(),ui->gap4->value()}};
    try {
        schedule=generateSchedule(batches,classrooms,invigilators,rules);
        for (size_t i=0; i<batches.size(); ++i) filters[i]->setChecked(true);
        ui->examCalendar->setSelectedDate(schedule.exams.front().date);
        displaySchedule();
    } catch (const std::exception &error) {
        invalidateSchedule();
        QMessageBox::warning(this,tr("Scheduling failed"),textOf(error.what()));
    }
}

bool MainWindow::visibleExam(const Exam &exam) const
{
    for (size_t i=0; i<batches.size(); ++i)
        if (batches[i].batchID==exam.batchID)
            return filters[i]->isChecked() && !hiddenElectives.count({exam.batchID,exam.course.code});
    return false;
}

QStringList MainWindow::sessionTimes(const Exam &exam) const
{
    bool am=exam.slot.Time=="AM";
    return {(am?ui->session9:ui->session14)->time().toString("HH:mm"),
            (am?ui->session12:ui->session17)->time().toString("HH:mm")};
}

void MainWindow::displaySchedule()
{
    auto *calendar=ui->examCalendar;
    calendar->setDateTextFormat(QDate(),QTextCharFormat());
    ui->dayExams->clear();
    int count=0;
    QTextCharFormat highlight;
    highlight.setBackground(QColor("#c4e6ff"));
    highlight.setForeground(QColor("#103660"));
    highlight.setFontWeight(QFont::Bold);
    for (const auto &e : schedule.exams) {
        if (!visibleExam(e)) continue;
        ++count;
        calendar->setDateTextFormat(e.date,highlight);
        if (e.date!=calendar->selectedDate()) continue;
        const auto times=sessionTimes(e);
        ui->dayExams->addItem(tr("%1 – %2   %3   •   %4 CH\n%5   %6\nRoom %7   •   %8   •   %9 students")
            .arg(times[0],times[1],textOf(e.batchID),QString::number(e.course.creditHours),
                 textOf(e.course.code),textOf(e.course.name),textOf(e.room.roomID),textOf(e.invigilator.name),QString::number(e.students)));
    }
    ui->dayHeading->setText(calendar->selectedDate().toString("dddd, d MMMM yyyy"));
    if (!ui->dayExams->count())
        ui->dayExams->addItem(count ? tr("No exams on this day. Select a highlighted date.")
                                    : tr("No exams to display."));
    ui->examStatus->setText(tr("%1 of %2 exams included in export").arg(count).arg(schedule.exams.size()));
    ui->exportBtn->setEnabled(count>0);
}

// Escape iCalendar text and fold long lines without splitting UTF-8 characters.
static QString icsText(QString text)
{
    return text.replace("\\","\\\\").replace(";","\\;").replace(",","\\,")
               .remove('\r').replace("\n","\\n");
}

static QByteArray calendarData(const vector<Exam> &exams, const function<QStringList(const Exam&)> &times)
{
    QByteArray result;
    auto line=[&](const QString &value){
        auto bytes=value.toUtf8();
        while (bytes.size()>75) {
            int cut=75;
            while ((bytes.at(cut)&0xc0)==0x80) --cut;
            result+=bytes.left(cut)+"\r\n";
            bytes=" "+bytes.mid(cut);
        }
        result+=bytes+"\r\n";
    };
    line("BEGIN:VCALENDAR");
    line("VERSION:2.0");
    line("PRODID:-//ExamPlanner//Exams//EN");
    const auto stamp=QDateTime::currentDateTimeUtc().toString("yyyyMMdd'T'HHmmss'Z'");
    for (const auto &e : exams) {
        auto clock=times(e);
        auto id=textOf(e.batchID)+"|"+textOf(e.course.code)+"|"+e.date.toString(Qt::ISODate);
        auto hash=QCryptographicHash::hash(id.toUtf8(),QCryptographicHash::Sha256).toHex();
        auto date=e.date.toString("yyyyMMdd")+"T";
        line("BEGIN:VEVENT");
        line("UID:"+QString::fromLatin1(hash)+"@examplanner.local");
        line("DTSTAMP:"+stamp);
        line("DTSTART:"+date+clock[0].remove(':')+"00");
        line("DTEND:"+date+clock[1].remove(':')+"00");
        line("SUMMARY:"+icsText(textOf(e.batchID+" "+e.course.code+" "+e.course.name)));
        line("LOCATION:"+icsText(textOf(e.room.roomID)));
        line("DESCRIPTION:"+icsText(QObject::tr("Invigilator: %1\nCredit hours: %2")
            .arg(textOf(e.invigilator.name)).arg(e.course.creditHours)));
        line("END:VEVENT");
    }
    line("END:VCALENDAR");
    return result;
}

void MainWindow::exportICS()
{
    vector<Exam> selected;
    for (const auto &e : schedule.exams)
        if (visibleExam(e)) selected.push_back(e);
    if (selected.empty()) return;
    auto path=QFileDialog::getSaveFileName(this,tr("Export selected batches"),
                                          documents()+"/exams.ics","Calendar (*.ics)");
    if (path.isEmpty()) return;

    if (!writeFile(path,calendarData(selected,[this](const Exam &e){return sessionTimes(e);})))
        QMessageBox::warning(this,tr("Export failed"),tr("Could not write the calendar file."));
}

bool MainWindow::editEnrollment(Batch &batch)
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Elective enrollment • %1").arg(textOf(batch.batchID)));
    auto *layout=new QVBoxLayout(&dialog);
    auto *hint=new QLabel(tr("Enter the student count for each elective (batch size %1). "
        "Keep a pair checked if anyone takes both or if you are unsure. "
        "Uncheck only pairs with no shared students.").arg(batch.studentCount));
    hint->setWordWrap(true);
    layout->addWidget(hint);
    vector<Course> options;
    for (const auto &c : batch.courses)
        if (c.type=="Elective") options.push_back(c);
    int n=int(options.size());
    auto *grid=new QTableWidget(n,n+2);
    grid->setObjectName("overlapMatrix");
    grid->setStyleSheet("QTableWidget { color:#142943; background:white; }");
    grid->setSelectionMode(QAbstractItemView::NoSelection);
    grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid->verticalHeader()->hide();
    QStringList headers{tr("Elective"),tr("Students")};
    for (const auto &course : options) headers<<textOf(course.code);
    grid->setHorizontalHeaderLabels(headers);
    for (int i=0;i<n;++i) {
        const auto &course=options[i];
        auto *label=new QTableWidgetItem(textOf(course.code+"  "+course.name));
        label->setToolTip(label->text());
        grid->setItem(i,0,label);
        auto *count=new QSpinBox;
        count->setRange(1,batch.studentCount);
        count->setValue(batch.groups.at(course.code).students);
        grid->setCellWidget(i,1,count);
        for (int j=0;j<n;++j) {
            auto *cell=new QTableWidgetItem;
            if (i==j) {
                cell->setFlags(Qt::NoItemFlags);
                cell->setBackground(QColor("#e3eaf2"));
            } else {
                cell->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
                cell->setToolTip(textOf(course.name+" / "+options[j].name));
                cell->setCheckState(hasStudentConflict(batch,course,options[j]) ? Qt::Checked : Qt::Unchecked);
            }
            grid->setItem(i,j+2,cell);
        }
    }
    grid->resizeColumnsToContents();
    grid->setColumnWidth(0,300);
    grid->setColumnWidth(1,105);
    grid->verticalHeader()->setDefaultSectionSize(44);
    connect(grid,&QTableWidget::itemChanged,&dialog,[grid](QTableWidgetItem *item){
        if (item->column()<2) return;
        const QSignalBlocker guard(grid);
        grid->item(item->column()-2,item->row()+2)->setCheckState(item->checkState());
    });
    layout->addWidget(grid);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
        map<string,ElectiveGroup> groups;
        for (int i=0;i<n;++i) {
            auto &group=groups[options[i].code];
            group.students=qobject_cast<QSpinBox*>(grid->cellWidget(i,1))->value();
            for (int j=0;j<n;++j) {
                if (i==j || grid->item(i,j+2)->checkState()==Qt::Checked) continue;
                group.disjoint.insert(options[j].code);
            }
        }
        const auto error = enrollmentError(groups, batch.studentCount);
        if (!error.empty()) {
            QMessageBox::warning(&dialog, tr("Enrollment conflict"), textOf(error));
            return;
        }
        batch.groups=std::move(groups);
        dialog.accept();
    });
    dialog.resize(810,410);
    return dialog.exec()==QDialog::Accepted;
}

void MainWindow::filterElectives()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Electives on calendar and in export"));
    auto *layout=new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(tr("Choose exams for the checked batches. Core courses stay visible.")));
    auto *list=new QListWidget;
    layout->addWidget(list);
    vector<pair<string,string>> keys;
    for (const auto &b : batches)
        for (const auto &c : b.courses) {
            if (c.type!="Elective") continue;
            keys.emplace_back(b.batchID,c.code);
            auto *item=new QListWidgetItem(textOf(b.batchID+"   "+c.code+"   "+c.name),list);
            item->setCheckState(hiddenElectives.count(keys.back()) ? Qt::Unchecked : Qt::Checked);
        }
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    dialog.resize(560,360);
    if (dialog.exec()!=QDialog::Accepted) return;
    hiddenElectives.clear();
    for (int i=0;i<list->count();++i)
        if (list->item(i)->checkState()!=Qt::Checked) hiddenElectives.insert(keys[i]);
    displaySchedule();
}
