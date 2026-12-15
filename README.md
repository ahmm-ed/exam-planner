# Campus Examination Date-Sheet Generator

ExamPlanner schedules exams for up to six batches, assigns rooms and invigilators, checks conflicts and exports filtered .ics calendars.

![ExamPlanner demo showing batch selection, scheduling and calendar export](evidence/demo.gif)

[Open the 30-second MP4](demo.mp4)

## Windows 10/11 (64-bit)

1. Extract the ZIP so `C:\ExamPlanner\CMakeLists.txt` exists.
2. Install [MSYS2](https://www.msys2.org/). Open **MSYS2 UCRT64** and run `pacman -Syu`. If it closes, reopen and repeat.
3. Run these commands in UCRT64. Only the last line is needed on later runs.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base}
cmake -S /c/ExamPlanner -B /c/ExamPlanner/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build /c/ExamPlanner/build --parallel 2
/c/ExamPlanner/build/ExamPlanner.exe
```

## Try the sample

Under **Batches → Load batches**, open `data/batches.json`. In **Datesheet**, select **4–29 January 2027** and click **Generate datesheet**. With default settings and resources, expect 20 exams across three batches.

![Generated datesheet](evidence/schedule.png)
![Warning when the end date precedes the start date](evidence/invalid-dates.png)

**Save Batches** writes JSON. Room and staff edits save automatically.

[Six-batch test results](evidence/test-results.png)
