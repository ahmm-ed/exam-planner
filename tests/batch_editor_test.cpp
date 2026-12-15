#include "mainwindow.h"
#include "batchdialog.h"
#include <QtWidgets>

static void check(bool ok, const char *what) {
    if (!ok) qFatal("Failed: %s",what);
}
template<class T> T *get(QObject *parent,const char *name) {
    auto obj=parent->findChild<T*>(name);
    check(obj!=nullptr,name);
    return obj;
}
static void click(QObject *parent,const char *name) {
    auto *button=get<QPushButton>(parent,name);
    check(button->isEnabled(),name);
    button->click();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    QApplication::processEvents();
}
static void chooseFile(const QString &path) {
    QTimer::singleShot(0,[path]{
        auto *dialog=dynamic_cast<QFileDialog*>(QApplication::activeModalWidget());
        check(dialog,"file chooser");
        dialog->selectFile(path);
        QMetaObject::invokeMethod(dialog,"accept",Qt::QueuedConnection);
    });
}
static void confirm() {
    QTimer::singleShot(0,[]{
        auto *question=dynamic_cast<QMessageBox*>(QApplication::activeModalWidget());
        check(question,"confirmation");
        question->button(QMessageBox::Yes)->click();
    });
}

int main(int argc,char **argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc,argv);
    QTemporaryDir temp;
    check(temp.isValid(),"temporary directory");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,temp.path());
    MainWindow window;
    window.resize(1000,650);
    window.show();
    get<QListWidget>(&window,"sidebar")->setCurrentRow(2);
    auto editor=[]{
        auto *d=dynamic_cast<BatchDialog*>(QApplication::activeModalWidget());
        check(d,"batch editor");
        return d;
    };
    auto *summary=get<QTableWidget>(&window,"batchSummary");
    click(&window,"addBatchBtn");
    auto *draft=editor();
    get<QComboBox>(draft,"batchDegree")->setCurrentText("BESE");
    auto *semester=get<QComboBox>(draft,"batchSemester");
    semester->setCurrentText("5");
    auto *choices=get<QTableWidget>(draft,"availableElectives");
    static_cast<QPushButton*>(choices->cellWidget(0,1))->click();
    QTimer::singleShot(0,[]{
        auto *box=dynamic_cast<QMessageBox*>(QApplication::activeModalWidget());
        check(box,"confirm loss of elective choices");
        box->button(QMessageBox::No)->click();
    });
    semester->setCurrentText("6");
    check(semester->currentText()=="5" && get<QTableWidget>(draft,"selectedElectives")->rowCount()==1,
          "declining curriculum change preserves selections");
    draft->reject();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    click(&window,"addBatchBtn");
    auto *d=editor();
    get<QComboBox>(d,"batchDegree")->setCurrentText("BESE");
    get<QComboBox>(d,"batchSemester")->setCurrentText("5");
    get<QSpinBox>(d,"studentCount")->setValue(45);
    click(d,"applyBatch");
    check(summary->rowCount()==1,"create batch without electives");
    click(&window,"manageElectives");
    d=editor();
    check(!get<QComboBox>(d,"batchDegree")->isEnabled(),"locked degree");
    auto *options=get<QTableWidget>(d,"availableElectives");
    auto *selected=get<QTableWidget>(d,"selectedElectives");
    check(options->rowCount()>2,"catalogue");
    QString code=options->item(2,0)->data(Qt::UserRole).toString();
    auto *search=get<QLineEdit>(d,"electiveSearch");
    search->setText(code);
    check(!options->isRowHidden(2),"search result");
    auto add=[&](int row){static_cast<QPushButton*>(options->cellWidget(row,1))->click();};
    add(2);
    search->clear();
    check(selected->item(0,0)->data(Qt::UserRole)==code,"selected by code");
    add(1);
    auto *tabs=d->findChild<QTabWidget*>();
    tabs->setCurrentIndex(2);
    auto *pairs=get<QListWidget>(d,"overlapPairs");
    check(pairs->count()==1,"one pair");
    pairs->item(0)->setCheckState(Qt::Unchecked);
    click(d,"applyBatch");
    check(editor()==d,"invalid total rejected");
    tabs->setCurrentIndex(1);
    static_cast<QSpinBox*>(selected->cellWidget(0,1))->setValue(20);
    static_cast<QSpinBox*>(selected->cellWidget(1,1))->setValue(25);
    click(d,"applyBatch");
    auto path=temp.filePath("roundtrip.json");
    chooseFile(path);
    click(&window,"saveBatchBtn");
    QFile file(path);
    check(file.open(QIODevice::ReadOnly),"saved JSON");
    auto groups=QJsonDocument::fromJson(file.readAll()).array().first().toObject()["groups"].toObject();
    check(groups[code].toObject()["students"].toInt()==25,"saved count");
    chooseFile(path);
    QTimer waitForConfirmation;
    QObject::connect(&waitForConfirmation,&QTimer::timeout,[&]{
        if (auto *box=dynamic_cast<QMessageBox*>(QApplication::activeModalWidget())) {
            waitForConfirmation.stop();
            box->button(QMessageBox::Yes)->click();
        }
    });
    waitForConfirmation.start(10);
    click(&window,"loadBatchBtn");
    click(&window,"manageElectives");
    d=editor();
    selected=get<QTableWidget>(d,"selectedElectives");
    check(selected->rowCount()==2,"reloaded electives");
    d->findChild<QTabWidget*>()->setCurrentIndex(2);
    check(get<QListWidget>(d,"overlapPairs")->item(0)->checkState()==Qt::Unchecked,"reloaded overlap");
    d->reject();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    get<QDateEdit>(&window,"endDate")->setDate(QDate::currentDate().addDays(35));
    click(&window,"generateBtn");
    auto *exportBtn=get<QPushButton>(&window,"exportBtn");
    check(exportBtn->isEnabled(),"generated schedule");
    click(&window,"manageElectives");
    d=editor();
    selected=get<QTableWidget>(d,"selectedElectives");
    static_cast<QPushButton*>(selected->cellWidget(0,2))->click();
    d->reject();
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    check(exportBtn->isEnabled(),"cancel keeps schedule");
    click(&window,"editBatch");
    click(editor(),"applyBatch");
    check(exportBtn->isEnabled(),"unchanged keeps schedule");
    auto *batchFilter=get<QCheckBox>(&window,"filter1");
    batchFilter->setChecked(false);
    click(&window,"editBatch");
    d=editor();
    get<QSpinBox>(d,"studentCount")->setValue(46);
    click(d,"applyBatch");
    check(!batchFilter->isChecked(),"batch remains hidden after edit");
    click(&window,"generateBtn");
    check(!batchFilter->isChecked() && !exportBtn->isEnabled(),"hidden after regeneration");
    batchFilter->setChecked(true);
    check(exportBtn->isEnabled(),"batch visible again");
    click(&window,"manageElectives");
    d=editor();
    selected=get<QTableWidget>(d,"selectedElectives");
    check(selected->rowCount()==2,"cancel keeps selections");
    for(int i=0;i<2;++i) static_cast<QPushButton*>(selected->cellWidget(0,2))->click();
    click(d,"applyBatch");
    check(!exportBtn->isEnabled(),"changed disables export");
    confirm();
    click(&window,"deleteBatch");
    check(summary->rowCount()==0,"delete confirmed batch");
    return 0;
}
