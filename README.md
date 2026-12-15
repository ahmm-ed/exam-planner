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

## Build and run

Open CMakeLists.txt in Qt Creator with a Qt 6.5 or newer desktop kit. Configure, build and run ExamPlanner. CMake copies the three CSV files to the build directory. Use the build directory as the working directory.
