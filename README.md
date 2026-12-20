# NUST Exam Planner

Create a single exam datesheet for up to six NUST batches. Exam Planner checks for clashes and assigns rooms and invigilators. You can then export a calendar for each batch.

[**Download for Windows (64-bit)**](https://github.com/ahmm-ed/exam-planner/releases/download/v1.0.0/ExamPlanner-v1.0.0-Windows-x64.zip) · [**Watch the 30-second demo**](docs/demo.mp4) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

[![Exam Planner schedules 20 exams for three batches and filters the calendar to seven BSCS exams](docs/demo.gif)](docs/demo.mp4)

NUST Exam Planner is an independent C++ and Qt 6 project. The demo uses sample data to show how exam scheduling works across three batches at NUST’s School of Electrical Engineering and Computer Science (SEECS).

## Try the example

Unzip the Windows download and run `ExamPlanner.exe` from the extracted folder. [Download the sample batches](https://github.com/ahmm-ed/exam-planner/raw/refs/heads/master/data/batches.json) and save the file as `batches.json`.

1. Choose **Load batches** and open `batches.json`. It includes BSDS semester 2, BSCS semester 5 and BESE semester 1.
2. Keep the default session times and preparation gaps. Leave Saturday and Sunday excluded.
3. Set the exam period to **4–29 January 2027** and generate the datesheet. Select a highlighted date to see the time, room and invigilator for each paper.

With the sample rooms and staff, you’ll get **20 exams across 8 days**. Leave only **BSCS-5** checked and export the calendar. The `.ics` file will contain all seven exams for that batch.

## Screenshots

| Setup | Scheduling rules |
| :---: | :---: |
| [![Batch sizes, core courses and electives](docs/screenshots/setup.png)](docs/screenshots/setup.png) | [![Session times, preparation gaps and daily limits](docs/screenshots/rules.png)](docs/screenshots/rules.png) |
| **Datesheet** | **BSCS semester 5** |
| [![January calendar with three exams on the first morning](docs/screenshots/schedule.png)](docs/screenshots/schedule.png) | [![Filtered datesheet with seven BSCS exams ready to export](docs/screenshots/filtered.png)](docs/screenshots/filtered.png) |

[Course catalogue](docs/screenshots/catalogue.png) · [Elective enrolment](docs/screenshots/electives.png) · [Rooms and invigilators](docs/screenshots/resources.png) · [Schedule analytics](docs/screenshots/analytics.png)

## How scheduling works

- The [credit-weighted scheduler](src/creditWeighted.cpp) tries to leave longer breaks before core papers that need more study time. A short exam period may leave too few days to meet every target.
- Two electives in a batch can share a session only when you confirm that no students take both.
- The [scheduler](src/scheduler.cpp) selects the smallest free room that fits the group and favours available invigilators with fewer duties.
- [Analytics](src/analyzer.cpp) counts full days between consecutive exams in each batch, including separate electives. Filtering the calendar changes the export, but the figures still cover the full datesheet.

The [sample catalogue](data/courses.csv) covers BSCS, BSDS, BSAI, BESE and BEE. Check course offerings, enrolments and room capacities before using a generated datesheet.

## Build from source

You’ll need Qt 6.5 or later and CMake 3.19 or later. In Qt Creator, open `CMakeLists.txt`, select a desktop kit, then build and run the app.

To build from the command line on Windows, open [MSYS2 UCRT64](https://www.msys2.org/) in the repository root and run the following commands.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
./build/release/ExamPlanner.exe
```
