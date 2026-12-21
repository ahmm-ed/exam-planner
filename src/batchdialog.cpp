#include "batchdialog.h"
#include <QtWidgets>
#include <algorithm>

namespace {
QString text(const string &s) { return QString::fromStdString(s); }
}

BatchDialog::BatchDialog(const vector<Course>& catalogue, const vector<Batch>& batches,
                         int index, QWidget *parent)
    : QDialog(parent), catalogue(catalogue), batches(batches), editing(index>=0)
{
    if (editing) draft=batches.at(index);
    setWindowTitle(editing ? tr("Edit batch") : tr("Add batch"));
    resize(920,575);
    setMinimumSize(760,490);
    setStyleSheet("QStackedWidget {background:transparent;border:none;}"
                  "QFrame#courseCard, QFrame#electiveQuestion {background:white;border:1px solid #dce4ef;border-radius:10px;}"
                  "QPushButton:focus {border:2px solid #0e3766;}"
                  "QLabel {background:transparent;}");
    auto *layout=new QVBoxLayout(this);
    layout->setContentsMargins(20,18,20,18);
    layout->setSpacing(12);
    auto *title=new QLabel(editing ? tr("Edit batch   ·   %1").arg(text(draft.batchID)) : tr("Add batch"));
    title->setStyleSheet("font:600 22px 'Segoe UI';");
    layout->addWidget(title);
    auto *progress=new QHBoxLayout;
    layout->addLayout(progress);
    steps={new QLabel(tr("Batch details")),new QLabel(tr("Electives"))};
    for (auto *step : steps) {
        step->setAlignment(Qt::AlignCenter);
        progress->addWidget(step,1);
    }
    pages=new QStackedWidget;
    layout->addWidget(pages,1);
    auto *details=new QWidget;
    pages->addWidget(details);
    auto *form=new QVBoxLayout(details);
    form->setContentsMargins(0,0,0,0);
    form->setSpacing(10);
    auto *fields=new QHBoxLayout;
    fields->setSpacing(12);
    form->addLayout(fields);
    degree=new QComboBox;
    semester=new QComboBox;
    students=new QLineEdit;
    degree->setObjectName("batchDegree");
    semester->setObjectName("batchSemester");
    students->setObjectName("studentCount");
    students->setPlaceholderText(tr("e.g. 50"));
    students->setValidator(new QIntValidator(1,maxStudents,students));
    if (editing) students->setText(QString::number(draft.studentCount));
    auto field=[fields](QString name,QWidget *widget,int stretch) {
        auto *column=new QVBoxLayout;
        column->addWidget(new QLabel(name));
        column->addWidget(widget);
        widget->setAccessibleName(name);
        fields->addLayout(column,stretch);
    };
    field(tr("Degree"),degree,5);
    field(tr("Semester"),semester,4);
    field(tr("Students in batch"),students,3);
    degree->addItem(tr("Select degree"));
    for (const auto &d : getDegrees(catalogue)) degree->addItem(text(d));
    auto updateSemesters=[this] {
        const QSignalBlocker guard(semester);
        semester->clear();
        semester->addItem(tr("Select semester"));
        for (int n : getSemesters(this->catalogue,degree->currentText().toStdString()))
            semester->addItem(tr("Semester %1").arg(n),n);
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
    core=new QScrollArea;
    core->setWidgetResizable(true);
    core->setStyleSheet("QScrollArea, QWidget#courseGrid {background:transparent;border:none;}");
    form->addWidget(core,1);
    summary=new QLabel;
    form->addWidget(summary);
    electiveQuestion=new QFrame;
    electiveQuestion->setObjectName("electiveQuestion");
    auto *question=new QHBoxLayout(electiveQuestion);
    question->setContentsMargins(14,12,14,12);
    question->setSpacing(16);
    auto *prompt=new QLabel(tr("Does this batch take electives?"));
    prompt->setStyleSheet("font-size:15px;font-weight:600;color:#142746;");
    question->addWidget(prompt);
    question->addStretch();
    no=new QRadioButton(tr("No"));
    yes=new QRadioButton(tr("Yes"));
    question->addWidget(no);
    question->addWidget(yes);
    form->addWidget(electiveQuestion);

    auto *choices=new QWidget;
    pages->addWidget(choices);
    auto *body=new QVBoxLayout(choices);
    electives=new QScrollArea;
    electives->setObjectName("electives");
    electives->setStyleSheet(core->styleSheet());
    electives->setWidgetResizable(true);
    body->addWidget(electives,1);

    connect(pages,&QStackedWidget::currentChanged,this,[this](int i){
        if (i==Details) {
            yes->setAutoExclusive(false);
            yes->setChecked(false);
            yes->setAutoExclusive(true);
        }
        refreshSelection();
    });
    auto *footer=new QHBoxLayout;
    message=new QLabel;
    message->setWordWrap(true);
    message->setStyleSheet("color:#a02727;");
    if (editing) {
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
    back=new QPushButton(tr("Back"));
    back->setAutoDefault(false);
    back->setStyleSheet(cancel->styleSheet());
    apply=new QPushButton(editing ? tr("Apply changes") : tr("Create batch"));
    apply->setObjectName("applyBatch");
    apply->setAutoDefault(false);
    footer->addWidget(cancel);
    footer->addWidget(back);
    footer->addWidget(apply);
    layout->addLayout(footer);
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    connect(apply,&QPushButton::clicked,this,&BatchDialog::validateAndApply);
    connect(back,&QPushButton::clicked,this,[this]{ pages->setCurrentIndex(pages->currentIndex()-1); });
    connect(yes,&QRadioButton::clicked,this,[this]{
        validateAndApply();
        if (pages->currentIndex()==Details) {
            yes->setAutoExclusive(false);
            yes->setChecked(false);
            yes->setAutoExclusive(true);
            apply->hide();
        }
    });
    connect(no,&QRadioButton::clicked,this,&BatchDialog::refreshSelection);
    connect(students,&QLineEdit::textChanged,this,[this]{
        draft.studentCount=students->text().toInt();
        refreshSelection();
    });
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
}
void BatchDialog::populate()
{
    if (!editing) {
        draft={};
        draft.degree=degree->currentText().toStdString();
        draft.semester=semester->currentData().toInt();
        draft.studentCount=students->text().toInt();
        draft.batchID=draft.degree+"-"+to_string(draft.semester);
    }
    draft.courses=getCourses(catalogue,draft.degree,draft.semester);
    options=getElectives(catalogue,draft.degree,draft.semester);
    electiveQuestion->setVisible(!options.empty());
    for (auto *choice : {yes,no}) {
        choice->setAutoExclusive(false);
        choice->setChecked(false);
        choice->setAutoExclusive(true);
    }
    no->setEnabled(!draft.courses.empty());
    if (!options.empty()) {
        if (editing && draft.groups.empty() && no->isEnabled()) no->setChecked(true);
    }

    electiveCards.clear();
    for (auto *area : {core,electives}) {
        auto *grid=new QWidget;
        grid->setObjectName("courseGrid");
        auto *cards=new QGridLayout(grid);
        cards->setContentsMargins(0,0,0,0);
        cards->setSpacing(10);
        cards->setAlignment(Qt::AlignTop);
        cards->setColumnStretch(0,1);
        cards->setColumnStretch(1,1);
        int index=0;
        for (const auto &course : (area==core ? draft.courses : options)) {
            auto *card=new QFrame(grid);
            card->setObjectName("courseCard");
            auto *content=new QHBoxLayout(card);
            content->setContentsMargins(14,10,14,10);
            content->setSpacing(10);
            auto *details=new QVBoxLayout;
            details->setSpacing(6);
            auto *name=new QLabel(text(course.name));
            name->setTextFormat(Qt::PlainText);
            name->setWordWrap(true);
            name->setStyleSheet("font-size:15px;font-weight:600;color:#142746;");
            details->addWidget(name);
            auto *badge=new QLabel(course.creditHours==1 ? tr("1 Credit Hour") :
                                   tr("%1 Credit Hours").arg(course.creditHours));
            badge->setStyleSheet("color:#174db7;background:#eaf1ff;border-radius:5px;"
                                 "font-size:12px;font-weight:600;padding:3px 8px;");
            details->addWidget(badge,0,Qt::AlignLeft);
            content->addLayout(details,1);
            cards->addWidget(card,index/2,index%2);
            ++index;
            if (area==core) continue;
            electiveCards.push_back(card);
            auto *check=new QCheckBox;
            check->setAccessibleName(text(course.name));
            content->insertWidget(0,check);
            auto *count=new QSpinBox;
            count->setButtonSymbols(QAbstractSpinBox::NoButtons);
            count->setRange(0,maxStudents);
            count->setSpecialValueText(" "); // Keep an unset count visually blank instead of showing zero.
            count->setAccessibleName(tr("Students in %1").arg(text(course.name)));
            count->setFixedWidth(92);
            content->addWidget(count);
            const auto group=draft.groups.find(course.code);
            if (group!=draft.groups.end()) {
                check->setChecked(true);
                count->setValue(group->second.students);
            }
            count->setVisible(check->isChecked());
            count->setEnabled(check->isChecked());
            connect(check,&QCheckBox::toggled,this,[this,count,code=course.code](bool checked){
                count->setEnabled(checked);
                count->setVisible(checked);
                if (checked) {
                    draft.groups[code].students=count->value();
                    count->setFocus();
                    count->selectAll();
                } else {
                    draft.groups.erase(code);
                    for (auto &[key,group] : draft.groups) {
                        group.disjoint.erase(code);
                        group.shared.erase(code);
                    }
                }
                refreshSelection();
            });
            connect(count,&QSpinBox::valueChanged,this,[this,code=course.code](int n){
                draft.groups.at(code).students=n;
                message->clear();
            });
        }
        area->setWidget(grid);
    }
    refreshSelection();
}

void BatchDialog::refreshSelection()
{
    message->clear();
    summary->setText(no->isChecked() && !draft.groups.empty() ?
        tr("Saving will remove the previously selected electives.") : QString());
    summary->setVisible(!summary->text().isEmpty());
    const int current=pages->currentIndex();
    const bool validCount=students->hasAcceptableInput() && draft.studentCount>0;
    if (!validCount && !students->text().isEmpty())
        message->setText(tr("Enter 1 to %1 students.").arg(maxStudents));
    apply->setEnabled(validCount && draft.semester>0 && (options.empty() || yes->isChecked() || no->isChecked()));
    steps[Details]->setVisible(yes->isChecked());
    steps[Electives]->setVisible(yes->isChecked());
    for (int i=Details;i<=Electives;++i) {
        steps[i]->setStyleSheet(i==current
            ? "padding:6px;color:#174db7;font-weight:600;border-bottom:2px solid #2563eb;"
            : "padding:6px;color:#52657d;border-bottom:2px solid #dce4ef;");
    }
    back->setVisible(current!=Details);
    apply->setVisible(current!=Details || options.empty() || no->isChecked());
}

void BatchDialog::validateAndApply()
{
    if (!students->hasAcceptableInput() || draft.studentCount<1) {
        message->setText(tr("Enter 1 to %1 students.").arg(maxStudents));
        students->setFocus();
        return;
    }
    if (!editing && isDuplicateBatch(batches,draft.degree,draft.semester)) {
        message->setText(tr("This batch already exists. Edit it in Add batches."));
        return;
    }
    if (pages->currentIndex()==Details && !options.empty()) {
        if (yes->isChecked()) {
            pages->setCurrentIndex(Electives);
            return;
        }
        if (!no->isChecked()) return;
        draft.groups.clear();
    }
    if (pages->currentIndex()==Electives) {
        if (draft.groups.empty()) {
            message->setText(draft.courses.empty() ? tr("Select at least one elective.") :
                             tr("Select an elective or go Back and choose No."));
            return;
        }
        for (size_t row=0;row<options.size();++row) {
            auto group=draft.groups.find(options[row].code);
            if (group==draft.groups.end()) continue;
            if (group->second.students<1 || group->second.students>draft.studentCount) {
                electives->ensureWidgetVisible(electiveCards[row]);
                electiveCards[row]->findChild<QSpinBox*>()->setFocus();
                message->setText(tr("Enter 1 to %1 students for %2.").arg(draft.studentCount).arg(text(options[row].code)));
                return;
            }
        }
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
