#include "batchdialog.h"
#include <QtWidgets>
#include <algorithm>

namespace {
QString text(const string &s) { return QString::fromStdString(s); }
QString description(const Course &c) {
    return text(c.name)+QString("   ·   %1 CH").arg(c.creditHours);
}
QTableWidget *courseTable(const QString &name, const QStringList &headers) {
    auto *table = new QTableWidget(0, headers.size());
    table->setObjectName(name);
    table->setAccessibleName(name);
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(50);
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setShowGrid(false);
    table->setColumnWidth(headers.size()-1,86);
    if (headers.size()==3) table->setColumnWidth(1,86);
    return table;
}
QPushButton *action(QTableWidget *table, const Course &c, const QString &verb) {
    int row=table->rowCount();
    table->insertRow(row);
    auto *item=new QTableWidgetItem(text(c.name)+"\n"+QString("%1 CH").arg(c.creditHours));
    item->setToolTip(description(c));
    item->setData(Qt::UserRole,text(c.code));
    table->setItem(row,0,item);
    auto *button=new QPushButton(verb);
    button->setAutoDefault(false);
    button->setAccessibleName(verb+" "+text(c.name));
    table->setCellWidget(row,table->columnCount()-1,button);
    return button;
}
}

BatchDialog::BatchDialog(const vector<Course>& catalogue, const vector<Batch>& batches,
                         int index, bool electivesFirst, QWidget *parent)
    : QDialog(parent), catalogue(catalogue), batches(batches), editing(index>=0)
{
    if (editing) draft=batches.at(index);
    setWindowTitle(editing ? tr("Edit batch") : tr("Add batch"));
    resize(920,575);
    setMinimumSize(760,490);
    setStyleSheet("QTabWidget::pane {background:white;border:1px solid #dce4ef;}"
                  "QTabBar::tab {padding:10px 18px;background:#e2e8f0;} QTabBar::tab:selected {background:white;color:#174db7;}"
                  "QTableWidget QPushButton {background:#ebf2ff;color:#174db7;padding:5px;margin:6px;}"
                  "QTableWidget QPushButton:hover {background:#d3e4ff;} QPushButton:focus {border:2px solid #0e3766;}"
                  "QLabel {background:transparent;} QTableWidget::item {padding-left:4px;}");
    auto *layout=new QVBoxLayout(this);
    layout->setContentsMargins(20,18,20,18);
    layout->setSpacing(12);
    auto *title=new QLabel(editing ? tr("Edit batch   ·   %1").arg(text(draft.batchID)) : tr("Add batch"));
    title->setStyleSheet("font:600 22px 'Segoe UI';");
    layout->addWidget(title);
    tabs=new QTabWidget;
    layout->addWidget(tabs,1);
    auto *details=new QWidget;
    tabs->addTab(details,tr("Details"));
    auto *form=new QVBoxLayout(details);
    auto *fields=new QHBoxLayout;
    form->addLayout(fields);
    degree=new QComboBox;
    semester=new QComboBox;
    students=new QSpinBox;
    degree->setObjectName("batchDegree");
    semester->setObjectName("batchSemester");
    students->setObjectName("studentCount");
    students->setRange(1,maxStudents);
    students->setValue(editing ? draft.studentCount : 1);
    auto field=[fields](QString name,QWidget *widget) {
        auto *column=new QVBoxLayout;
        column->addWidget(new QLabel(name));
        column->addWidget(widget);
        widget->setAccessibleName(name);
        fields->addLayout(column,1);
    };
    field(tr("Degree"),degree);
    field(tr("Semester"),semester);
    field(tr("Students in batch"),students);
    degree->addItem(tr("Select degree"));
    for (const auto &d : getDegrees(catalogue)) degree->addItem(text(d));
    auto updateSemesters=[this] {
        const QSignalBlocker guard(semester);
        semester->clear();
        semester->addItem(tr("Select semester"));
        for (int n : getSemesters(this->catalogue,degree->currentText().toStdString()))
            semester->addItem(QString::number(n),n);
        semester->setEnabled(degree->currentIndex()>0);
    };
    if (editing) degree->setCurrentText(text(draft.degree));
    updateSemesters();
    if (editing) {
        semester->setCurrentIndex(semester->findData(draft.semester));
        degree->setEnabled(false);
        semester->setEnabled(false);
    }
    form->addWidget(new QLabel(tr("Core courses")));
    core=new QListWidget;
    core->setSelectionMode(QAbstractItemView::NoSelection);
    form->addWidget(core,1);
    summary=new QLabel;
    form->addWidget(summary);
    pick=new QPushButton(tr("Manage electives"));
    pick->setAutoDefault(false);
    form->addWidget(pick,0,Qt::AlignLeft);
    auto *choices=new QWidget;
    tabs->addTab(choices,tr("Electives"));
    auto *body=new QVBoxLayout(choices);
    search=new QLineEdit;
    search->setObjectName("electiveSearch");
    search->setClearButtonEnabled(true);
    search->setPlaceholderText(tr("Search available electives"));
    body->addWidget(search);
    auto *columns=new QHBoxLayout;
    body->addLayout(columns,1);
    available=courseTable("availableElectives",{tr("Course"),""});
    selected=courseTable("selectedElectives",{tr("Course"),tr("Students"),""});
    matches=new QLabel;
    selection=new QLabel;
    for (auto *table : {available,selected}) {
        auto *side=new QVBoxLayout;
        side->addWidget(table==available ? matches : selection);
        side->addWidget(table);
        columns->addLayout(side,table==available ? 5 : 6);
    }
    body->addWidget(new QLabel(tr("Enter the number of students taking each selected course.")));
    auto *overlaps=new QWidget;
    tabs->addTab(overlaps,tr("Student overlaps"));
    auto *overlapLayout=new QVBoxLayout(overlaps);
    auto *hint=new QLabel(tr("Keep a pair checked if students take both exams or you are unsure. "
                             "Uncheck only if the two groups share no students."));
    hint->setWordWrap(true);
    overlapLayout->addWidget(hint);
    pairs=new QListWidget;
    pairs->setWordWrap(true);
    pairs->setObjectName("overlapPairs");
    overlapLayout->addWidget(pairs);
    connect(pairs,&QListWidget::itemChanged,this,[this](QListWidgetItem *item){
        auto a=item->data(Qt::UserRole).toString().toStdString();
        auto b=item->data(Qt::UserRole+1).toString().toStdString();
        if (item->checkState()==Qt::Checked) {
            draft.groups.at(a).disjoint.erase(b);
            draft.groups.at(b).disjoint.erase(a);
        } else {
            draft.groups.at(a).disjoint.insert(b);
            draft.groups.at(b).disjoint.insert(a);
        }
    });
    connect(tabs,&QTabWidget::currentChanged,this,[this](int i){
        if (i==2) buildPairs();
        if (i==1) search->setFocus();
    });
    auto *footer=new QHBoxLayout;
    message=new QLabel;
    message->setWordWrap(true);
    message->setStyleSheet("color:#a02727;");
    if (editing && !electivesFirst) {
        auto *remove=new QPushButton(tr("Delete batch"));
        remove->setObjectName("deleteBatch");
        remove->setAutoDefault(false);
        remove->setStyleSheet("QPushButton {background:white;color:#b42318;} QPushButton:hover {background:#ffeded;}");
        footer->addWidget(remove);
        connect(remove,&QPushButton::clicked,this,[this] {
            if (QMessageBox::question(this,tr("Delete batch"),
                tr("Delete %1 and its elective selections?").arg(text(draft.batchID)),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes)
                done(DeleteBatch);
        });
    }
    footer->addWidget(message,1);
    auto *cancel=new QPushButton(tr("Cancel"));
    cancel->setStyleSheet("background:#e2e8f0;color:#223955;");
    cancel->setAutoDefault(false);
    apply=new QPushButton(editing ? tr("Apply changes") : tr("Create batch"));
    apply->setObjectName("applyBatch");
    apply->setAutoDefault(false);
    footer->addWidget(cancel);
    footer->addWidget(apply);
    layout->addLayout(footer);
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    connect(apply,&QPushButton::clicked,this,&BatchDialog::validateAndApply);
    connect(pick,&QPushButton::clicked,this,[this]{ tabs->setCurrentIndex(1); });
    connect(search,&QLineEdit::textChanged,this,&BatchDialog::filter);
    connect(students,&QSpinBox::valueChanged,this,[this](int n){draft.studentCount=n;message->clear();});
    auto allowSwitch=[this] {
        if (draft.groups.empty()) return true;
        if (QMessageBox::question(this,tr("Change curriculum"),
            tr("Changing the degree or semester clears your elective selections. Continue?"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes) return true;
        const QSignalBlocker degreeGuard(degree), semesterGuard(semester);
        degree->setCurrentText(text(draft.degree));
        semester->setCurrentIndex(semester->findData(draft.semester));
        return false;
    };
    connect(degree,&QComboBox::currentIndexChanged,this,[this,updateSemesters,allowSwitch]{
        if (!allowSwitch()) return;
        updateSemesters();
        populate();
    });
    connect(semester,&QComboBox::currentIndexChanged,this,[this,allowSwitch]{
        if (allowSwitch()) populate();
    });
    populate();
    if (electivesFirst && !options.empty()) tabs->setCurrentIndex(1);
}
void BatchDialog::populate()
{
    if (!editing) {
        draft={};
        draft.degree=degree->currentText().toStdString();
        draft.semester=semester->currentData().toInt();
        draft.studentCount=students->value();
        draft.batchID=draft.degree+"-"+to_string(draft.semester);
    }
    draft.courses=getCourses(catalogue,draft.degree,draft.semester);
    core->clear();
    for (auto &c : draft.courses) core->addItem(description(c));
    options=getElectives(catalogue,draft.degree,draft.semester);
    available->setRowCount(0);
    search->clear();
    for (const auto &c : options) {
        auto *button=action(available,c,tr("Add"));
        connect(button,&QPushButton::clicked,this,[this,code=c.code]{
            draft.groups[code].students=students->value();
            refreshSelection();
        });
    }
    pick->setVisible(!options.empty());
    tabs->setTabEnabled(1,!options.empty());
    apply->setEnabled(draft.semester>0);
    refreshSelection();
}

void BatchDialog::filter()
{
    int count=0;
    const QString query=search->text().trimmed();
    for (int i=0;i<available->rowCount();++i) {
        const auto *item=available->item(i,0);
        const QString code=item->data(Qt::UserRole).toString();
        bool visible=!draft.groups.count(code.toStdString())
            && (item->text().contains(query,Qt::CaseInsensitive) || code.contains(query,Qt::CaseInsensitive));
        available->setRowHidden(i,!visible);
        count+=visible;
    }
    matches->setText(count ? tr("Available (%1)").arg(count) :
        (draft.groups.size()==options.size() ? tr("All electives selected") : tr("No matching electives")));
}

void BatchDialog::refreshSelection()
{
    message->clear();
    filter();
    selected->setRowCount(0);
    int credits=0;
    for (const auto &c : options) {
        if (!draft.groups.count(c.code)) continue;
        credits+=c.creditHours;
        auto *remove=action(selected,c,tr("Remove"));
        int row=selected->rowCount()-1;
        auto *count=new QSpinBox;
        count->setButtonSymbols(QAbstractSpinBox::NoButtons);
        count->setRange(1,maxStudents);
        count->setAccessibleName(tr("Students in %1").arg(text(c.name)));
        count->setValue(draft.groups.at(c.code).students);
        selected->setCellWidget(row,1,count);
        connect(count,&QSpinBox::valueChanged,this,[this,code=c.code](int n){
            draft.groups.at(code).students=n;
            message->clear();
        });
        connect(remove,&QPushButton::clicked,this,[this,code=c.code]{
            draft.groups.erase(code);
            for (auto &[key,group] : draft.groups) group.disjoint.erase(code);
            refreshSelection();
        });
    }
    selection->setText(tr("Selected (%1)   ·   %2 CH").arg(draft.groups.size()).arg(credits));
    summary->setText(!draft.semester ? tr("Choose a degree and semester to see courses.") :
        options.empty() ? tr("No electives offered this semester.") :
        tr("%1 selected out of %2 electives").arg(draft.groups.size()).arg(options.size()));
    tabs->setTabVisible(2,draft.groups.size()>1);
}

void BatchDialog::buildPairs()
{
    const QSignalBlocker guard(pairs);
    pairs->clear();
    map<string,string> names;
    for (const auto &course : options) names[course.code]=course.name;
    for (const auto &[a,group] : draft.groups) {
        for (const auto &[b,other] : draft.groups) {
            if (a>=b) continue;
            auto *item=new QListWidgetItem(text(names.at(a)+"  +  "+names.at(b)),pairs);
            item->setData(Qt::UserRole,text(a));
            item->setData(Qt::UserRole+1,text(b));
            item->setCheckState(group.disjoint.count(b) ? Qt::Unchecked : Qt::Checked);
        }
    }
}

void BatchDialog::validateAndApply()
{
    if (!editing && isDuplicateBatch(batches,draft.degree,draft.semester)) {
        message->setText(tr("This batch already exists. Edit it in Setup."));
        return;
    }
    const auto error=enrollmentError(draft.groups,draft.studentCount,options);
    if (!error.empty()) {
        message->setText(text(error));
        return;
    }
    if (draft.courses.empty() && draft.groups.empty()) {
        message->setText(tr("Select at least one course."));
        return;
    }
    for (auto &c : options)
        if (draft.groups.count(c.code)) draft.courses.push_back(c);
    accept();
}
