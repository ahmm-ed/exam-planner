#include <iostream>
#include <fstream>
#include <string>
#include "planner.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
using namespace std;



vector<string> getDegrees(const vector<Course>& courses)
{
    // Preserve the order of the catalogue, listing each degree once.
    vector<string> degrees;
    set<string> seen;
    for (const auto &course : courses)
        if (seen.insert(course.degree).second) degrees.push_back(course.degree);
    return degrees;
}

static vector<Course> coursesOfType(const vector<Course>& courses, const string &degree,
                                    int semester, const string &type)
{
    vector<Course> result;
    for (const auto &course : courses)
        if (course.degree == degree && course.semester == semester && course.type == type)
            result.push_back(course);
    return result;
}

vector<Course> getCourses(const vector<Course>& courses, string degree, int semester)
{
    return coursesOfType(courses, degree, semester, "Core");
}

vector<Course> getElectives(const vector<Course>& courses, string degree, int semester)
{
    return coursesOfType(courses, degree, semester, "Elective");
}

vector<int> getSemesters(const vector<Course>& courses, string degree) {
    vector<int> semesters;

    for (const Course& course : courses) {
        if (course.degree == degree) {
            semesters.push_back(course.semester);
        }
    }

    sort(semesters.begin(), semesters.end());
    semesters.erase(unique(semesters.begin(), semesters.end()), semesters.end());

    return semesters;
}

vector<Course> loadCourses() {
    ifstream file("data/courses.csv");
    if (!file) {
        throw runtime_error("Unable to open data/courses.csv");
    }

    vector<Course> courses;
    string line;
    getline(file, line); // Skip the column headings.
    int lineNumber = 1;

    while (getline(file, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        stringstream ss(line);
        Course course{};
        string semester, credits;
        auto invalidRow = [lineNumber]() {
            return runtime_error("Invalid course data at line " + to_string(lineNumber));
        };

        if (!getline(ss, course.degree, ',') ||
            !getline(ss, semester, ',') ||
            !getline(ss, course.code, ',') ||
            !getline(ss, course.name, ',') ||
            !getline(ss, credits, ',') ||
            !getline(ss, course.type)) {
            throw invalidRow();
        }

        // Require the entire numeric field to be valid, including its last character.
        istringstream semesterInput(semester), creditInput(credits);
        if (!(semesterInput >> course.semester) || !semesterInput.eof() ||
            !(creditInput >> course.creditHours) || !creditInput.eof() ||
            course.degree.empty() || course.code.empty() || course.name.empty() ||
            course.semester <= 0 || course.creditHours < 1 || course.creditHours > 5 ||
            (course.type != "Core" && course.type != "Elective")) {
            throw invalidRow();
        }

        courses.push_back(course);
    }

    if (file.bad()) throw runtime_error("Error reading data/courses.csv");
    if (courses.empty()) throw runtime_error("No courses found in data/courses.csv");
    return courses;
}

bool isDuplicateBatch(const vector<Batch> &batches, string degree, int semester)
{
    for (const auto &batch : batches)
        if (batch.degree == degree && batch.semester == semester) return true;
    return false;
}
