#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QMessageBox>
#include <QStandardPaths>
#include <algorithm>
#include <limits>

void MainWindow::initializeResources()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (resourcePath.isEmpty() && !folder.isEmpty())
        resourcePath = QDir(folder).filePath("resources.json");
    ui->resourcesSubtitle->setWordWrap(true);
    ui->resourcesSubtitle->setToolTip(QDir::toNativeSeparators(resourcePath));

    auto bind = [this](QTableWidget *table, QPushButton *add, QPushButton *button,
                       QPushButton *remove, bool room) {
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        button->setEnabled(false);
        remove->setEnabled(false);
        add->setEnabled(false); // Only enable after loading a valid resource file.
        connect(add,&QPushButton::clicked,this,[this,room]{ editResource(room,true); });
        connect(remove,&QPushButton::clicked,this,[this,room]{ removeResource(room); });
        connect(table, &QTableWidget::itemSelectionChanged, this, [table,button,remove] {
            button->setEnabled(!table->selectedItems().empty());
            remove->setEnabled(button->isEnabled());
        });
        connect(button, &QPushButton::clicked, this, [this,room] { editResource(room); });
        connect(table, &QTableWidget::cellDoubleClicked, this, [this,room] { editResource(room); });
    };
    bind(ui->roomsTable, ui->addRoomBtn, ui->editRoomBtn, ui->removeRoomBtn, true);
    bind(ui->staffTable, ui->addStaffBtn, ui->editStaffBtn, ui->removeStaffBtn, false);
    ui->staffTable->horizontalHeader()->setSectionResizeMode(0,QHeaderView::ResizeToContents);
    ui->staffTable->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
    ui->staffTable->horizontalHeader()->setSectionResizeMode(3,QHeaderView::ResizeToContents);
    try {
        if (resourcePath.isEmpty()) throw std::runtime_error("No local data folder available.");
        resources = loadResources(resourcePath);
    } catch (const std::exception &e) {
        // Avoid silently replacing a broken saved file with the bundled examples.
        ui->resourcesSubtitle->setText(tr("Resources unavailable. Check the file and restart."));
        QMessageBox::warning(this, tr("Resource file error"),
            tr("%1\nSaved resource location: %2\nCheck the saved file or the two default CSV files.")
                .arg(QString::fromUtf8(e.what()),QDir::toNativeSeparators(resourcePath)));
        return;
    }
    ui->addRoomBtn->setEnabled(true);
    ui->addStaffBtn->setEnabled(true);
    refreshResources();
    resourceStatus();
}

void MainWindow::refreshResources()
{
    ui->roomsTable->setRowCount(0);
    for (const auto &r : resources.rooms)
        appendRow(ui->roomsTable,{QString::fromStdString(r.roomID),QString::number(r.capacity)});
    ui->staffTable->setRowCount(0);
    for (const auto &p : resources.staff)
        appendRow(ui->staffTable,{QString::fromStdString(p.ID),QString::fromStdString(p.name),
            QString::number(p.maxDuties),p.isAvailable ? tr("Available") : tr("Unavailable")});
}

void MainWindow::resourceStatus(const QString &feedback)
{
    QStringList lines;
    if (!feedback.isEmpty()) lines << feedback;
    if (resources.rooms.empty()) lines << tr("Add a classroom to generate exams.");
    if (resources.staff.empty()) lines << tr("Add an invigilator to generate exams.");
    else if (std::none_of(resources.staff.begin(),resources.staff.end(),
                     [](const Invigilator &p){return p.isAvailable;}))
        lines << tr("Make at least one invigilator available to generate exams.");
    else if (needsRegeneration)
        lines << tr("Regenerate the datesheet before exporting.");
    else if (feedback.isEmpty())
        lines << tr("Choose Add or select a row to edit or remove it. Changes are saved on this computer.");
    ui->resourcesSubtitle->setText(lines.join("  "));
}

void MainWindow::editResource(bool room, bool adding)
{
    auto *table=room ? ui->roomsTable : ui->staffTable;
    const int row=adding ? table->rowCount() : table->currentRow();
    if (!adding && (row<0 || table->selectedItems().empty())) return;
    QString id=adding ? QString() : table->item(row,0)->text();
    QDialog dialog(this);
    if (adding) dialog.setWindowTitle(room ? tr("Add classroom") : tr("Add invigilator"));
    else dialog.setWindowTitle(room ? tr("Edit classroom") : tr("Edit invigilator"));
    dialog.setMinimumWidth(410);
    QFormLayout form(&dialog);
    form.setContentsMargins(22,20,22,20);
    form.setSpacing(14);
    auto *heading=new QLabel(adding ? dialog.windowTitle() : dialog.windowTitle()+"   /   "+id);
    heading->setTextFormat(Qt::PlainText);
    heading->setObjectName("resourceHeading");
    form.addRow(heading);

    QLineEdit idField;
    if (adding) {
        idField.setObjectName("resourceId");
        idField.setPlaceholderText(room ? tr("e.g. CR06") : tr("e.g. I04"));
        form.addRow(room ? tr("Room ID") : tr("Staff ID"),&idField);
    }
    QSpinBox number;
    QLineEdit name;
    QCheckBox available(tr("Available for exams"));
    if (room) {
        number.setObjectName("roomCapacity");
        number.setRange(1,std::numeric_limits<int>::max());
        number.setValue(adding ? 50 : resources.rooms.at(row).capacity);
        form.addRow(tr("Exam &capacity"),&number);
    } else {
        const auto staff=adding ? Invigilator{"","",maxSlots,true} : resources.staff.at(row);
        name.setObjectName("staffName");
        name.setText(QString::fromStdString(staff.name));
        number.setObjectName("staffLimit");
        number.setRange(1,maxSlots);
        number.setValue(staff.maxDuties);
        available.setObjectName("staffAvailable");
        available.setChecked(staff.isAvailable);
        form.addRow(tr("&Name"),&name);
        form.addRow(tr("Daily &duties"),&number);
        form.addRow(&available);
        auto *hint=new QLabel;
        auto showLimit=[this,hint,&number,&available] {
            int limit=available.isChecked() ? std::min(number.value(),ui->dailyDuties->value()) : 0;
            hint->setText(tr("Effective daily limit: %1  (Settings limit: %2)")
                          .arg(limit).arg(ui->dailyDuties->value()));
        };
        connect(&number,&QSpinBox::valueChanged,&dialog,showLimit);
        connect(&available,&QCheckBox::toggled,&dialog,showLimit);
        showLimit();
        form.addRow(hint);
    }
    auto *error=new QLabel;
    error->setWordWrap(true);
    error->setTextFormat(Qt::PlainText);
    error->setStyleSheet("color:#a02727;");
    form.addRow(error);
    QDialogButtonBox buttons(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Save)->setText(tr("Save changes"));
    buttons.button(QDialogButtonBox::Cancel)->setStyleSheet("background:#e2e8f0;color:#223955;");
    form.addRow(&buttons);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&] {
        // Work on a copy: Cancel, invalid input and disk errors preserve the live schedule.
        Resources edited=resources;
        if (adding) {
            id=idField.text().trimmed();
            bool duplicate=false;
            for (int i=0;i<table->rowCount();++i)
                if (table->item(i,0)->text().compare(id,Qt::CaseInsensitive)==0) duplicate=true;
            if (id.isEmpty() || duplicate) {
                error->setText(tr("Enter a unique ID."));
                idField.setFocus();
                return;
            }
            if (room) edited.rooms.push_back({id.toStdString(),0});
            else edited.staff.push_back({id.toStdString(),"",0,true});
        }
        if (room) {
            auto &value=edited.rooms.at(row).capacity;
            if (value==number.value()) return dialog.reject();
            value=number.value();
        } else {
            auto &person=edited.staff.at(row);
            const auto newName=name.text().trimmed().toStdString();
            if (newName.empty()) {
                error->setText(tr("Enter an invigilator name."));
                name.setFocus();
                return;
            }
            if (newName==person.name && number.value()==person.maxDuties &&
                available.isChecked()==person.isAvailable) return dialog.reject();
            person.name=newName;
            person.maxDuties=number.value();
            person.isAvailable=available.isChecked();
        }
        if (applyResources(edited,tr("%1 saved.").arg(id))) dialog.accept();
    });
    if (dialog.exec()==QDialog::Accepted) table->selectRow(row);
}

void MainWindow::removeResource(bool room)
{
    auto *table=room ? ui->roomsTable : ui->staffTable;
    const int row=table->currentRow();
    if (row<0 || table->selectedItems().empty()) return;
    const QString id=table->item(row,0)->text();
    QString question=room ? tr("Remove classroom %1?").arg(id)
                          : tr("Remove invigilator %1 (%2)?").arg(table->item(row,1)->text(),id);
    if (!schedule.exams.empty()) question+=tr("\nThis clears the current datesheet.");
    if (QMessageBox::question(this,tr("Confirm removal"),question,
                              QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;

    Resources edited=resources;
    if (room) edited.rooms.erase(edited.rooms.begin()+row);
    else edited.staff.erase(edited.staff.begin()+row);
    applyResources(edited,tr("%1 removed.").arg(id));
}

// Every action saves a copy first. A failed write keeps the original schedule and tables.
bool MainWindow::applyResources(const Resources &edited, const QString &feedback)
{
    try {
        saveResources(resourcePath,resources,edited);
    } catch (const std::exception &e) {
        QMessageBox::warning(this,tr("Nothing saved"),QString::fromUtf8(e.what()));
        return false;
    }
    resources=edited;
    refreshResources();
    updateDashboard();
    needsRegeneration=needsRegeneration || !schedule.exams.empty();
    invalidateSchedule();
    resourceStatus(feedback);
    return true;
}
