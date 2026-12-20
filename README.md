# ExamPlanner

ExamPlanner schedules university exams for up to six batches. Built with C++ and Qt 6, the desktop app assigns rooms and invigilators, checks for conflicts, and exports filtered calendars.

[**Download for Windows (64-bit, 14.3 MB)**](https://github.com/ahmm-ed/exam-planner/releases/download/v1.0.0/ExamPlanner-v1.0.0-Windows-x64.zip) | [Watch the 30-second demo](docs/demo.mp4) | [Build from source](#build-on-windows)

![ExamPlanner demo showing batch selection, scheduling and calendar export](docs/demo.gif)

## Run on Windows

1. Download `ExamPlanner-v1.0.0-Windows-x64.zip` from **Assets** on the [Releases](https://github.com/ahmm-ed/exam-planner/releases) page. GitHub's **Source code** archives require a separate build.
2. Right-click the ZIP and choose **Extract All**.
3. Run `ExamPlanner.exe` from the extracted folder. Keep the DLLs and subfolders in place. The ZIP includes the Qt runtime and sample data.

## Try the sample

1. Open **Batches → Load batches** and select [data/batches.json](data/batches.json) from the extracted folder or source repository.
2. In **Datesheet**, select **4–29 January 2027** and click **Generate datesheet**.
3. Open **Analytics** to check the result. With the default settings and resources, the three batches should have **20 exams across 8 days**.
4. Back in **Datesheet**, choose your batches and electives, then click **Export .ics**.

## Screenshots

| Dashboard | Datesheet |
| :---: | :---: |
| [![Selected batches and course counts](docs/screenshots/dashboard.png)](docs/screenshots/dashboard.png) | [![January exam calendar and room assignments](docs/screenshots/schedule.png)](docs/screenshots/schedule.png) |
| **Schedule Analytics** | **Resources** |
| [![Preparation gaps and same-day exam pairs](docs/screenshots/analytics.png)](docs/screenshots/analytics.png) | [![Classroom capacities and invigilator availability](docs/screenshots/resources.png)](docs/screenshots/resources.png) |

## How scheduling works

- [Credit-weighted scheduling](src/creditWeighted.cpp) gives longer breaks to core exams that need more preparation, when sessions allow. You set the target gaps by credit hours.
- The [scheduler](src/scheduler.cpp) picks the smallest available room that fits the group and favors eligible invigilators with fewer duties.
- Electives can share a session when enrollment records show no students take both exams.

The [analyzer](src/analyzer.cpp) counts exams, distinct exam dates and same-day pairs. It measures the shortest, longest and average breaks in full days between consecutive exams in each batch. Separate electives count too, so individual students may have different breaks.

**Save Batches** stores your selection as JSON. Room and staff changes save automatically on your computer.

## Build on Windows

On 64-bit Windows 10 or 11, use [MSYS2](https://www.msys2.org/) with CMake 3.19 or later and Qt 6.5 or later.

1. Clone or download the repository. In **MSYS2 UCRT64**, open the folder containing `CMakeLists.txt`.
2. Run `pacman -Syu`. If the terminal closes, reopen UCRT64, run the update again and return to the project folder.
3. Install the build tools and run the app.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 2
./build/release/ExamPlanner.exe
```

To reopen ExamPlanner, run the last command from the project folder.

## More examples

[Six-batch test results](docs/screenshots/test-results.png) | [Invalid date range warning](docs/screenshots/invalid-dates.png)
