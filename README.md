# ExamPlanner | Resource editing and scheduling

## Edit a resource

On **Resources**, use **Add** under Classrooms or Invigilators. Enter a unique ID for that list and fill in the details. IDs stay fixed after saving. Select a row and choose **Edit** or double-click it to change its details.

Choose **Remove** and confirm to delete the selected entry. Empty lists stay empty after restarting. To generate a schedule, add at least one room and one available invigilator.

- A room has a positive exam capacity. Each exam must fit in one room.
- An invigilator has a name, a daily limit of one or two duties, and an availability checkbox. Clear the checkbox to give someone no duties. The lower of their personal limit and the limit under Settings applies.
- **Save changes** writes the edits immediately. **Cancel** leaves the saved file and current schedule untouched. A real change clears existing assignments. Generate a new datesheet before exporting it.

## Where the data lives

The first run reads data/classrooms.csv and data/invigilators.csv. The first successful edit saves a complete resource list to resources.json under the current user's Qt AppLocalDataLocation. Hover over the Resources subtitle to see the exact path. On Windows it is normally under %LOCALAPPDATA%\ExamPlanner. This is separate from Save batches and from the build tree.

To return to the bundled defaults, close the app, move resources.json to a backup location, then reopen. If a saved file is damaged the app reports the error and leaves that file alone. A classroom or invigilator change in a CSV will only take effect when there is no saved resource list.

## Follow one edit through the code

1. resourceeditor.cpp opens a form for the selected row and edits a copy. resources.cpp validates the numbers, names and unique IDs.
2. A file lock protects the save. If another window has already changed the resources, restart before editing again. QSaveFile writes a replacement file and commits the entire document. Only after the write succeeds does the window use the new values.
3. The tables and dashboard refresh. Exam records contain copies of room and staff assignments, so a real edit invalidates those records and disables export.
4. Generate passes the current vectors and dates to generateSchedule in scheduler.cpp. Rooms are chosen by smallest free capacity that fits. An eligible invigilator with the fewest total assignments is preferred.

## Explain the harder parts

**Candidate and confirmed slots.** freeSessions tries bookings on copies. If a batch has 30 possible sessions and needs five, reserving all 30 would block the other batches. Only the five selected sessions are booked for real.

**Most Gaps First.** mostGaps.cpp reserves enough later slots for the remaining courses, then ranks the actual free days between exams. Weekend days can count toward preparation. A longer break goes to a higher-priority course. A short exam can use the second session of a day. This is a heuristic, so a scheduling failure does not prove no solution exists.

**Electives.** A group records its student count and the codes of groups that share no students with it. Unknown overlap is treated as a conflict. enrollment.cpp checks that groups known to be mutually separate fit inside the batch. For example, three separate groups of 25 need 75 places even though any pair fits a batch of 60.

**Final check.** validateSchedule counts required exams and checks dates, student conflicts, capacity, room and staff bookings, and daily limits. A set rejects a second booking with the same ID in one session.

## Build and run

Open CMakeLists.txt in Qt Creator with a Qt 6.5 or newer desktop kit. Configure, build and run ExamPlanner. CMake copies the three CSV files to the build directory. Use the build directory as the working directory.
