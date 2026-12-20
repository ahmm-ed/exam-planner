# NUST Exam Planner

Create a single exam datesheet for up to six NUST batches. Exam Planner checks for clashes, assigns rooms and invigilators, and exports a calendar for each batch. It is an independent C++ and Qt 6 project.

[**Download for Windows**](#download) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

[![Exam Planner schedules 20 exams for three batches and filters the calendar to seven BSCS exams](docs/demo.gif)](docs/demo.mp4)

## Download

1. Open the [latest release](https://github.com/ahmm-ed/exam-planner/releases/latest) and download `ExamPlanner-…-Windows-x64.zip` under **Assets**.
2. Right-click the zip, choose **Extract All…**, and extract it to a folder of your choice.
3. Open the extracted folder and run `ExamPlanner.exe`. Keep all the files in the folder together; the app needs them to start.

If Windows shows **“Windows protected your PC”**, choose **More info → Run anyway**. The app isn’t code-signed, so Windows warns about it the first time. To skip the warning, right-click the zip before extracting, choose **Properties**, tick **Unblock**, and click **OK**.

## Screenshots

| Setup | Scheduling rules |
| :---: | :---: |
| [![Batch sizes, core courses and electives](docs/screenshots/setup.png)](docs/screenshots/setup.png) | [![Session times, preparation gaps and daily limits](docs/screenshots/rules.png)](docs/screenshots/rules.png) |
| **Datesheet** | **Filtered by batch** |
| [![January calendar with three exams on the first morning](docs/screenshots/schedule.png)](docs/screenshots/schedule.png) | [![Filtered datesheet with seven BSCS exams ready to export](docs/screenshots/filtered.png)](docs/screenshots/filtered.png) |

[Course catalogue](docs/screenshots/catalogue.png) · [Elective enrolment](docs/screenshots/electives.png) · [Rooms and invigilators](docs/screenshots/resources.png) · [Schedule analytics](docs/screenshots/analytics.png)

## How scheduling works

- The [credit-weighted scheduler](src/creditWeighted.cpp) tries to leave longer breaks before core papers that need more study time. A short exam period may leave too few days to meet every target.
- Two electives in a batch can share a session only when you confirm that no students take both.
- The [scheduler](src/scheduler.cpp) selects the smallest free room that fits the group and favours available invigilators with fewer duties.
- [Analytics](src/analyzer.cpp) counts full days between consecutive exams in each batch, including separate electives. Filtering the calendar changes the export, but the figures still cover the full datesheet.

The included [course catalogue](data/courses.csv) covers BSCS, BSDS, BSAI, BESE and BEE. Check course offerings, enrolments and room capacities before using a generated datesheet.

## Build from source

You’ll need Qt 6.5 or later and CMake 3.19 or later. In Qt Creator, open `CMakeLists.txt`, select a desktop kit, then build and run the app.

To build from the command line on Windows, open [MSYS2 UCRT64](https://www.msys2.org/) in the repository root and run:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
./build/release/ExamPlanner.exe
```
