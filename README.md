# NUST Exam Planner

Plan exams for up to six batches in one datesheet. Exam Planner assigns rooms and invigilators, checks scheduling constraints and exports the full timetable as a calendar file. This is an independent C++ and Qt 6 desktop project.

[**Download for Windows**](#download) · [**View full-size GIF**](https://raw.githubusercontent.com/ahmm-ed/exam-planner/master/docs/exam-planner-v2.gif) · [**Download MP4**](docs/demo.mp4?raw=true) · [Screenshots](#screenshots) · [Build from source](#build-from-source)

![Exam Planner demo showing 12 exams across six days and a 100-student exam split between two rooms](docs/exam-planner-v2.gif)

## Download

Open [GitHub Releases](https://github.com/ahmm-ed/exam-planner/releases) and choose a Windows x64 package under **Assets**.

- **Self-extracting EXE** — Run the v2 package, choose a folder and click **Extract**.
- **Portable ZIP** — Right-click the ZIP and choose **Extract All**.

Open the extracted folder and run **ExamPlanner.exe**. Keep the DLLs and subfolders together. Qt is included. The Windows packages are unsigned.

## Try the sample datesheet

1. In **Add batches**, click **Load existing batches** and open the included [data/batches.json](data/batches.json). The sample has three batches. The demo above creates two from scratch.
2. Check room capacities and staff availability under **Confirm rooms & staff**.
3. In **Dates & preferences**, set the exam sessions and excluded days. Open **Advanced settings** to adjust preparation gaps and daily limits.
4. In **Generate & review**, choose 4–29 January 2027, select **Evenly Spaced** and click **Generate**.
5. Select a highlighted day to see room assignments. Use **View analytics** to check preparation gaps or **Export calendar (.ics)** to save all exams in one file.

## Scheduling methods

| Method | How it places exams |
| --- | --- |
| [Credit-Based Spacing](src/creditWeighted.cpp) (default) | Uses the preparation gap for each credit value. A short exam period may leave too few days to meet every target. |
| Highest Credit First | Places higher-credit papers first in the earliest available sessions for each batch. |
| Evenly Spaced | Spreads each batch’s exams across eligible days and uses the nearest feasible session when a target is unavailable. |

The [scheduler](src/scheduler.cpp) picks the smallest available room that fits. If a batch needs multiple rooms, it uses the fewest available rooms it can and assigns an invigilator to each. The calendar keeps the exam as a single event.

New electives in a batch are scheduled in separate sessions. Check for students taking exams across batches before sharing the datesheet. The [course catalogue](data/courses.csv) covers BSCS, BSDS, BSAI, BESE and BEE.

## Screenshots

| Add batches | Select electives |
| :---: | :---: |
| [![Two BSCS batches](docs/screenshots/setup.png)](docs/screenshots/setup.png) | [![Elective enrolments](docs/screenshots/electives.png)](docs/screenshots/electives.png) |
| **Scheduling rules** | **Rooms and invigilators** |
| [![Session times and advanced settings](docs/screenshots/rules.png)](docs/screenshots/rules.png) | [![Room capacities and staff availability](docs/screenshots/resources.png)](docs/screenshots/resources.png) |
| **Datesheet** | **Analytics** |
| [![One exam split across two rooms](docs/screenshots/schedule.png)](docs/screenshots/schedule.png) | [![Preparation gaps for 12 exams](docs/screenshots/analytics.png)](docs/screenshots/analytics.png) |

[View the course catalogue](docs/screenshots/catalogue.png)

## Build from source

You’ll need Qt 6.5 or later and CMake 3.19 or later. In Qt Creator, open `CMakeLists.txt`, select a desktop kit, then build and run the app.

To build from the command line on Windows, open [MSYS2 UCRT64](https://www.msys2.org/) in the repository root and run:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
./build/release/ExamPlanner.exe
```
