# NUST Exam Planner

[![Latest release](https://img.shields.io/github/v/release/ahmm-ed/exam-planner?label=latest%20release)](https://github.com/ahmm-ed/exam-planner/releases/latest)
[![Qt 6](https://img.shields.io/badge/Qt-6-41CD52)](https://doc.qt.io/qt-6/)

NUST Exam Planner is a Windows app for planning exams at NUST SEECS. Create one datesheet (exam timetable) for up to six batches across BSCS, BSDS, BSAI, BESE and BEE using the built-in [course catalogue](data/courses.csv).

[**Download for Windows**](https://github.com/ahmm-ed/exam-planner/releases/latest) · [How it works](#how-it-works) · [Build from source](#build-from-source)

![NUST Exam Planner schedules 12 exams for two BSCS batches and splits a 100-student exam between two rooms](docs/exam-planner-v2.gif)

## Features

- Split a large exam across rooms, with one invigilator per room.
- Check for clashes within a batch, double bookings and daily limits.
- Choose from three [scheduling methods](#scheduling-methods).
- Edit room capacities, staff availability and duty limits.
- Review exam days, preparation gaps and same-day exams in analytics.
- Export the full datesheet as one `.ics` calendar file.

## How it works

1. **Add batches.** Choose a degree and semester, such as BSCS Semester 3, to load the core courses. Enter the batch size and enrolment for each elective.
2. **Set dates.** Choose session times and excluded days under **Dates & preferences**. In **Generate & review**, select the start and end dates.
3. **Generate and export.** Pick a scheduling method and click **Generate**. Select a day to review rooms and staff, then click **Export calendar (.ics)**.

| Elective enrolment | Schedule analytics |
| :---: | :---: |
| [![Select electives and enter student counts](docs/screenshots/electives.png)](docs/screenshots/electives.png) | [![Review exam days and preparation gaps](docs/screenshots/analytics.png)](docs/screenshots/analytics.png) |

## Download

For **Windows 10 or 11 (64-bit)**, choose a package under **Assets** on the [latest release](https://github.com/ahmm-ed/exam-planner/releases/latest). Both include Qt.

- **EXE** — Run the self-extracting package, choose a folder and click **Extract**.
- **ZIP** — Right-click the archive and choose **Extract All**.

Open the extracted folder and run `ExamPlanner.exe`. Keep the DLLs and subfolders together.

 If [Microsoft Defender SmartScreen](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app#step-6-handle-smartscreen-for-new-apps) shows “Windows protected your PC”, choose **More info** and then **Run anyway** only if you downloaded the file from this repository’s releases and trust it.

## Scheduling methods

| Method | How it places exams |
| --- | --- |
| [Credit-Based Spacing](src/creditWeighted.cpp) (default) | Uses the preparation gap for each credit value. A short exam period may leave too few days to meet every target. |
| Highest Credit First | Places higher-credit papers first in the earliest available sessions for each batch. |
| Evenly Spaced | Spreads each batch’s exams across eligible days and uses the nearest feasible session when a target is unavailable. |

The [scheduler](src/scheduler.cpp) uses the fewest available rooms that fit the batch. A split exam appears as one calendar event.

New electives in a batch are scheduled in separate sessions. Before sharing the datesheet, check the current semester’s course offerings and any students taking exams across batches.

## Build from source

You’ll need Qt 6.5 or later and CMake 3.19 or later. In Qt Creator, open `CMakeLists.txt`, select a desktop kit, then build and run the app.

To build from the command line on Windows, open [MSYS2 UCRT64](https://www.msys2.org/) in the repository root and run:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
./build/release/ExamPlanner.exe
```
