#include "batchdialog.h"
#include <QCloseEvent>
#include <QPainter>
#include <QDialogButtonBox>
#include <QDialog>
#include <QFileDialog>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextCharFormat>
#include <QCryptographicHash>
#include <algorithm>

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHeaderView>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent, const QString &resourceFile)
    : QMainWindow(parent), ui(new Ui::MainWindow), resourcePath(resourceFile)
{
    ui->setupUi(this);
    try {
        courses = loadCourses();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, tr("Course file error"), QString::fromStdString(error.what()));
    }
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
    initializeNavigation();
    ui->dayExams->viewport()->installEventFilter(this);
    ui->dayExams->setSelectionMode(QAbstractItemView::NoSelection);
    ui->dayExams->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->dayExams->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    for (auto *table : findChildren<QTableWidget *>()) {
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->verticalHeader()->hide();
        table->setShowGrid(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
    }
    ui->coursesTable->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    ui->coursesTable->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
    ui->startDate->setDate(QDate::currentDate());
    ui->endDate->setDate(QDate::currentDate().addDays(13));
    ui->examCalendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    ui->examCalendar->setFirstDayOfWeek(Qt::Monday);
    ui->examCalendar->setGridVisible(false);
    ui->examCalendar->setAttribute(Qt::WA_StyledBackground);
    ui->examCalendar->layout()->setContentsMargins(12,10,12,12);
    QTextCharFormat weekdays;
    weekdays.setForeground(QColor("#60728b"));
    weekdays.setFontPointSize(9);
    weekdays.setFontWeight(QFont::DemiBold);
    ui->examCalendar->setHeaderTextFormat(weekdays);
    if (auto *view=ui->examCalendar->findChild<QAbstractItemView*>())
        view->setMouseTracking(true);
    initializePlanner();
}

MainWindow::~MainWindow()
{
    delete ui;
}
void MainWindow::initializeNavigation()
{
    auto link = [this](QPushButton *button, QWidget *page, int step = 0) {
        connect(button, &QPushButton::clicked, this, [this, page] {
            ui->pages->setCurrentWidget(page);
        });
        if (!step) return;

        // Qt picks the matching badge when a navigation button is checked.
        QIcon badge;
        for (bool active : {false, true}) {
            QPixmap image(52, 52);
            image.setDevicePixelRatio(2);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(active ? "#ffffff" : "#203960"));
            painter.drawRoundedRect(QRectF(0, 0, 26, 26), 5, 5);
            painter.setPen(QColor(active ? "#1d4ed8" : "#b7d6ff"));
            painter.setFont(button->font());
            painter.drawText(QRect(0, 0, 26, 26), Qt::AlignCenter, QString::number(step));
            painter.end();
            badge.addPixmap(image, QIcon::Normal, active ? QIcon::On : QIcon::Off);
        }
        button->setIcon(badge);
        button->setIconSize(QSize(26, 26));
        button->setAccessibleName(tr("Step %1: %2").arg(step).arg(button->text()));
    };
    link(ui->setupNav, ui->batchesPage, 1);
    link(ui->rulesNav, ui->settingsPage, 2);
    link(ui->datesheetNav, ui->datesheetPage, 3);
    link(ui->resourcesNav, ui->resourcesPage);
    link(ui->coursesNav, ui->coursesPage);
    ui->setupNav->click();
    connect(ui->rulesBtn, &QPushButton::clicked, ui->rulesNav, &QPushButton::click);
    connect(ui->datesheetBtn, &QPushButton::clicked, ui->datesheetNav, &QPushButton::click);

    // Keep the analytics layout editable in Designer, but present it as a dialog.
    ui->pages->removeWidget(ui->analyticsPage);
    auto *dialog = new QDialog(this);
    dialog->setObjectName("analyticsDialog");
    dialog->setWindowTitle(tr("Schedule analytics"));
    auto *layout = new QVBoxLayout(dialog);
    layout->addWidget(ui->analyticsPage);
    ui->analyticsPage->show();
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    connect(ui->analyticsBtn, &QPushButton::clicked, dialog, &QDialog::open);
    dialog->resize(650, 500);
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

        appendRow(ui->coursesTable,{name,QString::number(c.creditHours),
                                    QString::fromStdString(c.type)});
        totalCredits += c.creditHours;
        row++;
    }

    ui->totalCourses->setText(
        "Total courses: " + QString::number(row));

    ui->totalCredits->setText(
        "Credit hours: " + QString::number(totalCredits));
}

namespace {
QString textOf(const string &s) { return QString::fromStdString(s); }

}

void MainWindow::appendRow(QTableWidget *table, const QStringList &values)
{
    int row = table->rowCount();
    table->insertRow(row);
    for (int i=0; i<values.size(); ++i) {
        auto *cell=new QTableWidgetItem(values[i]);
        cell->setToolTip(values[i]);
        table->setItem(row,i,cell);
    }
}

namespace {
QString documents() { return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation); }

bool writeFile(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit();
}
}

void MainWindow::initializePlanner()
{
    initializeResources();

    ui->settingsSubtitle->hide();
    ui->gapPanel->hide();
    ui->limitPanel->hide();
    connect(ui->advancedSettings,&QPushButton::toggled,this,[this](bool expanded){
        ui->advancedSettings->setText(expanded ? tr("−   Advanced settings") : tr("+   Advanced settings"));
        ui->gapPanel->setVisible(expanded);
        ui->limitPanel->setVisible(expanded);
    });
    settings(false);
    for (auto *gap : {ui->gap1,ui->gap2,ui->gap3,ui->gap4}) {
        auto updateUnit = [gap](int days) {
            gap->setSuffix(days == 1 ? tr(" day") : tr(" days"));
        };
        updateUnit(gap->value());
        connect(gap, &QSpinBox::valueChanged, this, updateUnit);
    }

    connect(ui->addBatchBtn,&QPushButton::clicked,this,[this]{editBatch();});
    connect(ui->saveBatchBtn,&QPushButton::clicked,this,&MainWindow::saveSelectedBatches);
    ui->loadBatchBtn->setEnabled(true);
    connect(ui->loadBatchBtn,&QPushButton::clicked,this,&MainWindow::loadSelectedBatches);
    connect(ui->generateBtn,&QPushButton::clicked,this,&MainWindow::generate);
    connect(ui->editDatesBtn,&QPushButton::clicked,this,[this]{
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Edit dates"));
        QFormLayout form(&dialog);
        QDateEdit start(ui->startDate->date()), end(ui->endDate->date());
        for (auto *field : {&start,&end}) {
            field->setDisplayFormat(ui->startDate->displayFormat());
            field->setCalendarPopup(true);
        }
        form.addRow(tr("Start"),&start);
        form.addRow(tr("End"),&end);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons.button(QDialogButtonBox::Ok)->setText(tr("Apply dates"));
        form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            if (end.date()<start.date()) {
                QMessageBox::warning(&dialog,tr("Edit dates"),tr("End date must be on or after the start date."));
                return;
            }
            dialog.accept();
        });
        if (dialog.exec()!=QDialog::Accepted) return;
        ui->startDate->setDate(start.date());
        ui->endDate->setDate(end.date());
    });
    connect(ui->algorithmCombo,&QComboBox::currentIndexChanged,this,&MainWindow::invalidateSchedule);
    connect(ui->exportBtn,&QPushButton::clicked,this,&MainWindow::exportICS);
    connect(ui->examCalendar,&QCalendarWidget::selectionChanged,this,&MainWindow::displaySchedule);
    connect(ui->examCalendar,&QCalendarWidget::currentPageChanged,this,&MainWindow::displaySchedule);
    for (auto *date : {ui->startDate,ui->endDate})
        connect(date,&QDateEdit::dateChanged,this,&MainWindow::invalidateSchedule);
    auto rulesChanged = [this] {
        settings(true);
        invalidateSchedule();
    };
    for (auto *time : {ui->session9,ui->session12,ui->session14,ui->session17})
        connect(time,&QTimeEdit::timeChanged,this,rulesChanged);
    for (auto *spin : {ui->gap1,ui->gap2,ui->gap3,ui->gap4,ui->dailyExams,ui->dailyDuties})
        connect(spin,&QSpinBox::valueChanged,this,rulesChanged);
    for (auto *day : {ui->excludeSaturday,ui->excludeSunday})
        connect(day,&QCheckBox::toggled,this,rulesChanged);
    displaySelectedBatches();
}

void MainWindow::editBatch(int index)
{
    if (index<0 && batches.size()>=maxBatches) return;
    auto *dialog=new BatchDialog(courses,batches,index,this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog,&QDialog::finished,this,[this,dialog,index](int result){
        if (result==BatchDialog::DeleteBatch) {
            batches.erase(batches.begin()+index);
            displaySelectedBatches(true);
            return;
        }
        if (result!=QDialog::Accepted) return;
        const Batch &draft=dialog->resultBatch();
        if (index<0) {
            batches.push_back(draft);
        } else {
            auto &original=batches.at(index);
            // Core courses and batch identity are fixed while editing.
            bool same=original.studentCount==draft.studentCount &&
                      original.groups.size()==draft.groups.size();
            for (const auto &[code,g] : draft.groups) {
                const auto it=original.groups.find(code);
                if (it==original.groups.end() || it->second.students!=g.students ||
                    it->second.disjoint!=g.disjoint || it->second.shared!=g.shared) same=false;
            }
            if (same) return;
            original=draft;
        }
        displaySelectedBatches(true);
    });
    dialog->open();
}

void MainWindow::displaySelectedBatches(bool changed)
{
    dirty=changed;
    needsRegeneration=changed && (needsRegeneration || !schedule.exams.empty());
    if (!resources.rooms.empty()) resourceStatus();
    ui->saveStatus->clear();
    if (needsRegeneration) ui->saveStatus->setText(tr("Unsaved changes. Regenerate the datesheet."));
    auto *area=new QWidget;
    area->setObjectName("cardArea");
    auto *cards=new QVBoxLayout(area);
    cards->setContentsMargins(0,0,8,0);
    cards->setSpacing(12);
    const bool empty=batches.empty();
    ui->batchesTitle->setVisible(!empty);
    ui->addBatchBtn->setVisible(!empty);
    ui->loadBatchBtn->setVisible(!empty);
    ui->saveBatchBtn->setVisible(!empty || dirty);
    ui->rulesBtn->setVisible(!empty);
    if (empty) {
        auto *title=new QLabel(tr("Create your examination datesheet"));
        title->setObjectName("welcomeTitle");
        auto *intro=new QLabel(tr("Start by adding a batch. We’ll load its courses automatically\n"
                                  "and help you schedule examinations."));
        intro->setObjectName("welcomeSubtitle");
        intro->setAlignment(Qt::AlignCenter);
        auto *add=new QPushButton(tr("+ Add your first batch"));
        add->setObjectName("firstBatchBtn");
        add->setEnabled(!courses.empty());
        auto *load=new QPushButton(tr("Load existing batches"));
        load->setObjectName("loadExistingBtn");
        load->setStyleSheet("QPushButton {background:transparent;color:#164eb4;}"
                            "QPushButton:hover {background:#e3eeff;}");
        connect(add,&QPushButton::clicked,this,[this]{editBatch();});
        connect(load,&QPushButton::clicked,this,&MainWindow::loadSelectedBatches);
        cards->addStretch();
        cards->addWidget(title,0,Qt::AlignHCenter);
        cards->addWidget(intro,0,Qt::AlignHCenter);
        cards->addSpacing(8);
        cards->addWidget(add,0,Qt::AlignHCenter);
        cards->addWidget(load,0,Qt::AlignHCenter);
        cards->addStretch();
    } else {
        ui->batchesTitle->setText(tr("Add batches (%1)").arg(batches.size()));
    }
    for (int i=0;i<int(batches.size());++i) {
        const auto &b=batches[i];
        auto *card=new QFrame;
        card->setObjectName("batchPanel");
        auto *body=new QVBoxLayout(card);
        body->setContentsMargins(16,14,16,14);
        body->setSpacing(14);
        auto *header=new QHBoxLayout;
        header->setSpacing(12);
        auto *title=new QLabel(textOf(b.degree));
        title->setObjectName("batchHeading");
        title->setStyleSheet("font-size:26px; font-weight:700; color:#162a49;");
        header->addWidget(title);
        auto *semester=new QLabel(tr("Semester %1").arg(b.semester));
        semester->setStyleSheet("background:#e3eeff; color:#1556c9; font-size:15px;"
                                "font-weight:600; padding:3px 11px; border-radius:13px;");
        header->addWidget(semester,0,Qt::AlignVCenter);
        header->addStretch();
        body->addLayout(header);

        auto *edit=new QPushButton(tr("Edit batch"));
        edit->setObjectName("editBatch");
        edit->setStyleSheet("QPushButton {background:#e3eeff;color:#1556c9;} QPushButton:hover {background:#d9e6ff;}");
        edit->setAccessibleName(edit->text()+" "+textOf(b.batchID));
        body->addWidget(edit,0,Qt::AlignLeft);
        connect(edit,&QPushButton::clicked,this,[this,i]{editBatch(i);});
        cards->addWidget(card);
    }
    if (!batches.empty()) cards->addStretch();
    if (auto *previous=ui->batchScroll->takeWidget()) previous->deleteLater();
    ui->batchScroll->setWidget(area);
    updateSetup();
    invalidateSchedule();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (dirty && QMessageBox::question(this,tr("Unsaved batches"),
        tr("Discard unsaved changes and close? Choose No to return and save."),
        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) {
        event->ignore();
        return;
    }
    event->accept();
}

void MainWindow::updateSetup()
{
    int count=0, available=0;
    for (const auto &b : batches) count+=int(b.courses.size());
    for (const auto &person : resources.staff) available+=person.isAvailable && person.maxDuties>0;
    ui->addBatchBtn->setEnabled(batches.size()<maxBatches && !courses.empty());
    ui->saveBatchBtn->setEnabled(!batches.empty() || dirty);
    ui->generateBtn->setEnabled(count && available && !resources.rooms.empty());
    QString reason;
    if (resources.rooms.empty()) reason=tr("Check classroom and staff data on Resources.");
    else if (!available) reason=tr("Make an invigilator available on Resources.");
    else if (!count) reason=tr("Add a batch in Setup first.");
    ui->generateBtn->setToolTip(reason);
}

void MainWindow::updateAnalytics()
{
    ui->analyticsBtn->setVisible(!schedule.exams.empty());
    const ScheduleAnalytics analytics = analyzeSchedule(schedule);
    ui->examCountValue->setNum(analytics.examCount);
    ui->examDaysValue->setNum(analytics.examDays);
    ui->sameDayValue->setNum(analytics.sameDayPairs);

    if (analytics.gapCount > 0) {
        ui->avgGapValue->setText(tr("%1 days").arg(analytics.avgPrepGap, 0, 'f', 1));
        ui->minGapValue->setText(analytics.minPrepGap == 1 ? tr("1 day") : tr("%1 days").arg(analytics.minPrepGap));
        ui->maxGapValue->setText(analytics.maxPrepGap == 1 ? tr("1 day") : tr("%1 days").arg(analytics.maxPrepGap));
    } else {
        ui->avgGapValue->setText(tr("N/A"));
        ui->minGapValue->setText(tr("N/A"));
        ui->maxGapValue->setText(tr("N/A"));
    }

    const bool showGapHint = !schedule.exams.empty() && analytics.gapCount == 0;
    ui->analyticsCaption->setVisible(showGapHint);
    if (showGapHint)
        ui->analyticsCaption->setText(tr("Preparation gaps require at least two exams in the same batch."));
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
            QJsonArray disjoint, shared;
            for (const auto &other : group.disjoint) disjoint.append(textOf(other));
            for (const auto &other : group.shared) shared.append(textOf(other));
            groups.insert(textOf(code),QJsonObject{{"students",group.students},{"disjoint",disjoint},{"shared",shared}});
        }
        rows.append(QJsonObject{{"groups",groups},{"degree",textOf(b.degree)},{"semester",b.semester},
                                {"students",b.studentCount},{"electives",selected}});
    }
    if (!writeFile(path,QJsonDocument(rows).toJson()))
        QMessageBox::warning(this,tr("Save failed"),tr("Could not write the batch file."));
    else {
        dirty=false;
        ui->saveStatus->setText(tr("Batches saved."));
    }
}

void MainWindow::loadSelectedBatches()
{
    const QString path=QFileDialog::getOpenFileName(this,tr("Load batches"),documents(),"JSON (*.json)");
    if (path.isEmpty()) return;
    QFile file(path);
    auto invalid=[this]{ QMessageBox::warning(this,tr("Load failed"),
        tr("Check the batch file and course catalogue. Current batches were kept.")); };
    if (!file.open(QIODevice::ReadOnly)) return invalid();
    const auto document=QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) return invalid();
    const auto rows=document.array();
    if (rows.size()>maxBatches) return invalid();
    vector<Batch> loaded;
    for (const auto &value : rows) {
        const auto row=value.toObject();
        Batch b{};
        b.degree=row["degree"].toString().toStdString();
        b.semester=row["semester"].toInt();
        b.studentCount=row["students"].toInt();
        b.batchID=b.degree+"-"+to_string(b.semester);
        if (isDuplicateBatch(loaded,b.degree,b.semester) || b.studentCount<1 ||
            b.studentCount>BatchDialog::maxStudents || !row["electives"].isArray()) return invalid();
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
                if (entry.contains("shared") && !entry["shared"].isArray()) return invalid();
                for (const auto &v : entry["shared"].toArray()) {
                    if (!v.isString()) return invalid();
                    group.shared.insert(v.toString().toStdString());
                }
            }
        }
        const auto error = enrollmentError(b.groups, b.studentCount, b.courses);
        if (!error.empty()) {
            QMessageBox::warning(this, tr("Load failed"),
                tr("%1: %2\nCurrent batches were kept.").arg(textOf(b.batchID), textOf(error)));
            return;
        }
        loaded.push_back(b);
    }
    if ((dirty || !batches.empty()) && QMessageBox::question(this,tr("Load batches"),
        tr("Replace current batches, discard unsaved changes and clear the datesheet?"))!=QMessageBox::Yes) return;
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
    QSettings store("ExamPlanner",QCoreApplication::applicationName());
    const bool timesValid=validTimes();
    for (auto *time : {ui->session9,ui->session12,ui->session14,ui->session17}) {
        if (!save) time->setTime(store.value(time->objectName(),time->time()).toTime());
        else if (timesValid) store.setValue(time->objectName(),time->time());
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
        ui->settingsSubtitle->setVisible(!timesValid || store.status()!=QSettings::NoError);
        ui->settingsSubtitle->setText(!timesValid ? tr("Set two non-overlapping sessions to save these times.")
                                                  : tr("Could not save rules."));
    }
}

void MainWindow::invalidateSchedule()
{
    if (!schedule.exams.empty()) needsRegeneration=true;
    schedule.exams.clear();
    displaySchedule();
    updateAnalytics();
}

void MainWindow::generate()
{
    if (!validTimes()) {
        QMessageBox::warning(this,tr("Session times"),tr("Correct the session times in Scheduling Rules."));
        return;
    }
    Rules rules{ui->startDate->date(),ui->endDate->date(),ui->excludeSaturday->isChecked(),
        ui->excludeSunday->isChecked(),ui->dailyExams->value(),ui->dailyDuties->value(),
        {0,ui->gap1->value(),ui->gap2->value(),ui->gap3->value(),ui->gap4->value()},
        static_cast<SchedulingMethod>(ui->algorithmCombo->currentIndex())};
    try {
        schedule=generateSchedule(batches,resources.rooms,resources.staff,rules);
        if (needsRegeneration)
            ui->saveStatus->clear();
        needsRegeneration=false;
        resourceStatus();
        ui->examCalendar->setSelectedDate(schedule.exams.front().date);
        displaySchedule();
        updateAnalytics();
    } catch (const std::exception &error) {
        invalidateSchedule();
        QMessageBox::warning(this,tr("Scheduling failed"),textOf(error.what()));
    }
}

QStringList MainWindow::sessionTimes(const Exam &exam) const
{
    bool am=exam.slot.Time=="AM";
    return {(am?ui->session9:ui->session14)->time().toString("HH:mm"),
            (am?ui->session12:ui->session17)->time().toString("HH:mm")};
}

static QLabel *examCardTitle(const QString &text)
{
    auto *title = new QLabel(text);
    title->setStyleSheet("font-weight: bold; font-size: 17px; color: #102340;");
    title->setWordWrap(true);
    return title;
}

void MainWindow::displaySchedule()
{
    auto *calendar=ui->examCalendar;
    calendar->setDateTextFormat(QDate(),QTextCharFormat());
    QTextCharFormat weekend, outside;
    weekend.setForeground(QColor("#77859a"));
    outside.setForeground(QColor("#a0aec0"));
    calendar->setWeekdayTextFormat(Qt::Saturday,ui->excludeSaturday->isChecked() ? weekend : QTextCharFormat());
    calendar->setWeekdayTextFormat(Qt::Sunday,ui->excludeSunday->isChecked() ? weekend : QTextCharFormat());
    const QDate first(calendar->yearShown(),calendar->monthShown(),1);
    const auto start=ui->startDate->date(), end=ui->endDate->date();
    // Include the adjacent months' dates shown in the six calendar rows.
    const auto gridStart=first.addDays(first.dayOfWeek()==Qt::Monday ? -7 : 1-first.dayOfWeek());
    for (int day=0;day<42;++day) {
        const auto date=gridStart.addDays(day);
        if (date<start || date>end) calendar->setDateTextFormat(date,outside);
    }
    ui->dayExams->clear();
    QTextCharFormat highlight;
    highlight.setBackground(QColor("#e0edff"));
    highlight.setForeground(QColor("#174db7"));
    highlight.setFontWeight(QFont::Bold);
    vector<const Exam *> morning, afternoon;
    for (const auto &e : schedule.exams) {
        calendar->setDateTextFormat(e.date,highlight);
        if (e.date!=calendar->selectedDate()) continue;
        if (e.slot.Time=="AM") morning.push_back(&e);
        else afternoon.push_back(&e);
    }
    auto addSession = [this](const QString &name, const vector<const Exam *> &exams) {
        if (exams.empty()) return;
        auto times = sessionTimes(*exams.front());
        auto *heading = new QListWidgetItem(name + "     " + times.join(" – "), ui->dayExams);
        auto font = heading->font();
        font.setBold(true);
        heading->setFont(font);
        for (const auto *exam : exams) addExamCard(*exam);
    };
    addSession(tr("Morning"), morning);
    addSession(tr("Afternoon"), afternoon);
    const int daily = int(morning.size()+afternoon.size());
    ui->dayHeading->setText(calendar->selectedDate().toString("dddd, d MMMM yyyy"));
    const bool generated=!schedule.exams.empty();
    ui->startDateLabel->setVisible(!generated);
    ui->endDateLabel->setVisible(!generated);
    ui->startDate->setVisible(!generated);
    ui->endDate->setVisible(!generated);
    ui->periodSummary->setVisible(generated);
    ui->periodControls->setStretch(0,generated ? 0 : 2);
    ui->periodControls->setStretch(1,generated ? 0 : 2);
    ui->periodControls->setStretch(2,generated ? 4 : 0);
    ui->exportBtn->setVisible(generated);
    if (!generated) {
        if (!ui->generateBtn->isEnabled()) ui->dayExams->addItem(ui->generateBtn->toolTip());
        ui->examStatus->setText(needsRegeneration ? tr("Inputs changed. Regenerate the datesheet.") : QString());
    } else {
        ui->dateRange->setText(ui->startDate->text()+" – "+ui->endDate->text());
        if (!daily) {
            auto *item = new QListWidgetItem(ui->dayExams);
            ui->dayExams->setItemWidget(item, examCardTitle(tr("No exams today")));
        }
        ui->examStatus->clear();
    }
    fitExamCards();
    ui->exportBtn->setEnabled(!schedule.exams.empty());
}
void MainWindow::addExamCard(const Exam& exam)
{
    QWidget* card = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(card);
    // The list stylesheet's item padding already spaces the card from its border.
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(examCardTitle(textOf(exam.course.name)));

    QLabel* batch = new QLabel(textOf(exam.batchID));
    batch->setStyleSheet("background: #EEF2F7; color: #475569; font-size: 12px;"
                         "border-radius: 8px; padding: 1px 8px;");
    layout->addWidget(batch,0,Qt::AlignLeft);

    // Details: small grey labels over semi-bold values, kept to the left.
    QGridLayout* grid = new QGridLayout();
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(2);
    const QStringList labels{tr("Room"), tr("Invigilator"), tr("Students")};
    for (int column=0; column<labels.size(); ++column) {
        QLabel* label = new QLabel(labels[column]);
        label->setStyleSheet("font-size: 12px; color: #64748B;");
        grid->addWidget(label, 0, column);
    }
    int row=1;
    for (const auto &assignment : exam.assignments) {
        const QStringList values{textOf(assignment.room.roomID),textOf(assignment.invigilator.name),
                                 QString::number(assignment.students)};
        for (int column=0;column<values.size();++column) {
            auto *value=new QLabel(values[column]);
            value->setStyleSheet("font-weight: 600; color: #182941;");
            grid->addWidget(value,row,column);
        }
        ++row;
    }
    grid->setColumnStretch(labels.size(), 1);

    layout->addLayout(grid);

    QListWidgetItem* item = new QListWidgetItem(ui->dayExams);
    ui->dayExams->setItemWidget(item, card);
}

// Size each card for the list's current width so wrapped course names are
// not clipped, rather than using a width-less sizeHint().
void MainWindow::fitExamCards()
{
    // Qt places an item widget inside the item's padding (12px) and border (1px)
    // from the list stylesheet, so the card is that much smaller on every side.
    const int inset=13;
    const int width=ui->dayExams->viewport()->width();
    for (int i=0; i<ui->dayExams->count(); ++i) {
        auto *item=ui->dayExams->item(i);
        auto *card=ui->dayExams->itemWidget(item);
        if (!card) continue;
        card->ensurePolished();
        int height=card->hasHeightForWidth() ? card->heightForWidth(width-2*inset) : -1;
        if (height<0) height=card->sizeHint().height();
        item->setSizeHint(QSize(width, height+2*inset));
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched==ui->dayExams->viewport() && event->type()==QEvent::Resize)
        fitExamCards();
    return QMainWindow::eventFilter(watched, event);
}

// Escape iCalendar text and fold long lines without splitting UTF-8 characters.
static QString icsText(QString text)
{
    return text.replace("\\","\\\\").replace(";","\\;").replace(",","\\,")
               .remove('\r').replace("\n","\\n");
}

void MainWindow::exportICS()
{
    if (schedule.exams.empty()) return;
    const auto path=QFileDialog::getSaveFileName(this,tr("Export calendar"),
                                                documents()+"/exams.ics","Calendar (*.ics)");
    if (path.isEmpty()) return;

    QByteArray result;
    auto line=[&result](const QString &value){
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
    for (const auto &e : schedule.exams) {
        auto clock=sessionTimes(e);
        auto id=textOf(e.batchID)+"|"+textOf(e.course.code)+"|"+e.date.toString(Qt::ISODate);
        auto hash=QCryptographicHash::hash(id.toUtf8(),QCryptographicHash::Sha256).toHex();
        auto date=e.date.toString("yyyyMMdd")+"T";
        line("BEGIN:VEVENT");
        line("UID:"+QString::fromLatin1(hash)+"@examplanner.local");
        line("DTSTAMP:"+stamp);
        line("DTSTART:"+date+clock[0].remove(':')+"00");
        line("DTEND:"+date+clock[1].remove(':')+"00");
        line("SUMMARY:"+icsText(textOf(e.batchID+" "+e.course.code+" "+e.course.name)));
        QStringList locations, details;
        for (const auto &assignment : e.assignments) {
            const auto room=textOf(assignment.room.roomID);
            const auto person=textOf(assignment.invigilator.name);
            locations.append(room);
            details.append(e.assignments.size()==1 ? tr("Invigilator: %1").arg(person) :
                tr("%1: %2 students, invigilator: %3").arg(room).arg(assignment.students).arg(person));
        }
        details.append(tr("Credit hours: %1").arg(e.course.creditHours));
        line("LOCATION:"+icsText(locations.join(", ")));
        line("DESCRIPTION:"+icsText(details.join("\n")));
        line("END:VEVENT");
    }
    line("END:VCALENDAR");

    if (!writeFile(path,result))
        QMessageBox::warning(this,tr("Export failed"),tr("Could not write the calendar file."));
}
