#pragma once
#include "planner.hpp"
#include <QString>

// CSVs are the starting data. After the first edit, the user owns a complete
// local snapshot, separate from both the build directory and saved batches.
struct Resources {
    vector<Classroom> rooms;
    vector<Invigilator> staff;
};

Resources loadResources(const QString &path);
void saveResources(const QString &path, const Resources &original, const Resources &edited);
