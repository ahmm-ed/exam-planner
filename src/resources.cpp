#include "resources.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QLockFile>
#include <stdexcept>

namespace {
void validate(const Resources &resources)
{
    set<string> roomIDs, staffIDs;
    for (const auto &room : resources.rooms) {
        if (room.roomID.empty() || !roomIDs.insert(room.roomID).second)
            throw runtime_error("Missing or duplicate room ID: " + room.roomID);
        if (room.capacity < 1)
            throw runtime_error("Invalid capacity for " + room.roomID);
    }
    for (const auto &person : resources.staff) {
        if (person.ID.empty() || !staffIDs.insert(person.ID).second)
            throw runtime_error("Missing or duplicate staff ID: " + person.ID);
        if (person.name.empty() || person.maxDuties < 1 || person.maxDuties > maxSlots)
            throw runtime_error("Check name and daily limit for " + person.ID);
    }
}

// The two bundled CSV files have a simple fixed format with no quoted fields.
Resources readDefaults()
{
    Resources data;
    for (const QString &fileName : {QString("classrooms"), QString("invigilators")}) {
        QFile file("data/" + fileName + ".csv");
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            throw runtime_error("Cannot open " + file.fileName().toStdString());
        file.readLine(); // column names
        int lineNumber = 1;
        while (!file.atEnd()) {
            ++lineNumber;
            QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (line.isEmpty()) continue;
            auto fields = line.split(',');
            for (auto &field : fields) field = field.trimmed();
            const string id = fields[0].toStdString();
            if (fileName == "classrooms" && fields.size() == 2) {
                data.rooms.push_back({id, fields[1].toInt()});
            } else if (fileName == "invigilators" && fields.size() == 4 &&
                       (fields[3] == "true" || fields[3] == "false")) {
                data.staff.push_back({id, fields[1].toStdString(), fields[2].toInt(), fields[3] == "true"});
            } else {
                throw runtime_error(file.fileName().toStdString() + ": invalid row " + to_string(lineNumber));
            }
        }
        if (file.error() != QFile::NoError) throw runtime_error(file.errorString().toStdString());
    }
    if (data.rooms.empty() || data.staff.empty())
        throw runtime_error("The default classroom and invigilator files must contain data.");
    return data;
}

Resources readSnapshot(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) throw runtime_error(file.errorString().toStdString());
    auto root = QJsonDocument::fromJson(file.readAll()).object();
    if (root["version"].toInt() != 1) throw runtime_error("Invalid resource file or version.");
    // Empty lists are valid after removing the last entry. Missing lists indicate a broken file.
    if (!root["rooms"].isArray() || !root["staff"].isArray())
        throw runtime_error("Missing room or staff list.");
    Resources data;
    for (const auto &value : root["rooms"].toArray()) {
        auto row = value.toObject();
        data.rooms.push_back({row["id"].toString().trimmed().toStdString(), row["capacity"].toInt()});
    }
    for (const auto &value : root["staff"].toArray()) {
        auto row = value.toObject();
        if (!row["available"].isBool()) throw runtime_error("Missing or invalid staff availability.");
        data.staff.push_back({row["id"].toString().trimmed().toStdString(),
                              row["name"].toString().trimmed().toStdString(),
                              row["maxDuties"].toInt(), row["available"].toBool()});
    }
    return data;
}
}

Resources loadResources(const QString &path)
{
    Resources data = QFileInfo::exists(path) ? readSnapshot(path) : readDefaults();
    validate(data);
    return data;
}

static QByteArray snapshotBytes(const Resources &data)
{
    QJsonArray rooms, staff;
    for (const auto &room : data.rooms)
        rooms.append(QJsonObject{{"id", QString::fromStdString(room.roomID)}, {"capacity", room.capacity}});
    for (const auto &p : data.staff)
        staff.append(QJsonObject{{"id", QString::fromStdString(p.ID)}, {"name", QString::fromStdString(p.name)},
                                 {"maxDuties", p.maxDuties}, {"available", p.isAvailable}});

    return QJsonDocument(QJsonObject{{"version",1},{"rooms",rooms},{"staff",staff}}).toJson();
}

void saveResources(const QString &path, const Resources &original, const Resources &edited)
{
    validate(edited);
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        throw runtime_error("Could not create the resource folder.");
    // Compare and write under one lock so a second window cannot undo a newer edit.
    QLockFile lock(path + ".lock");
    if (!lock.tryLock(0))
        throw runtime_error("Cannot lock the resource file. Check folder permissions or try again.");
    if (snapshotBytes(loadResources(path)) != snapshotBytes(original))
        throw runtime_error("Resources changed elsewhere. Restart the planner before editing.");
    const auto bytes = snapshotBytes(edited);
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
        throw runtime_error(out.errorString().toStdString());
}
