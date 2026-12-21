#pragma once
#include <QDate>
#include <array>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace std;
using Date = QDate;

struct TimeSlot {
    string Time; // AM or PM
};

struct Course {
    string code;
    string name;
    string degree;
    int semester;
    int creditHours;
    string type;
};

// Missing overlap information is treated conservatively.
struct ElectiveGroup {
    int students = 0;
    set<string> disjoint; // Codes of courses sharing no students with this one.
    set<string> shared; // Confirmed overlaps. Unanswered pairs remain uncertain.
};

struct Batch {
    string batchID;
    string degree;
    int semester;
    int studentCount;
    vector<Course> courses;
    map<string,ElectiveGroup> groups;
};

struct Classroom {
    string roomID;
    int capacity;
};

struct Invigilator {
    string ID;
    string name;
    int maxDuties;
    bool isAvailable = true;
};

struct RoomAssignment {
    Classroom room;
    Invigilator invigilator;
    int students;
};

struct Exam {
    Course course;
    string batchID;
    Date date;
    TimeSlot slot;
    vector<RoomAssignment> assignments;
    int students = 0;
};

struct Schedule {
    vector<Exam> exams;
};

struct ScheduleAnalytics {
    int examCount = 0;
    int examDays = 0;
    double avgPrepGap = 0.0;
    int minPrepGap = 0;
    int maxPrepGap = 0;
    int sameDayPairs = 0;
    int gapCount = 0;
};
constexpr int maxBatches = 6;
constexpr int maxSlots = 2; // Morning and afternoon.

vector<Course> loadCourses();

vector<string> getDegrees(const vector<Course>& courses);

vector<int> getSemesters(const vector<Course>& courses, string degree);

vector<Course> getCourses(const vector<Course>& courses, string degree, int semester);

vector<Course> getElectives(const vector<Course>& courses, string degree, int semester);

bool isDuplicateBatch(const vector<Batch>& batches, string degree, int semester);

enum class SchedulingMethod { CreditBasedSpacing, HighestCreditFirst, EvenlySpaced };

// A snapshot of the settings used for one scheduling run.
struct Rules {
    QDate start, end;
    bool excludeSaturday, excludeSunday;
    int examsPerDay, dutiesPerDay;
    array<int, 5> gaps;
    SchedulingMethod method = SchedulingMethod::CreditBasedSpacing;
};

vector<Date> generateDates(const Rules &rules);
int getPreparationGap(const Course &course, const Rules &rules);
void creditWeighted(vector<Exam> &sessions, const Batch &batch, const Rules &rules);
Schedule generateSchedule(vector<Batch> batches, const vector<Classroom> &rooms,
                          const vector<Invigilator> &staff, const Rules &rules);
void validateSchedule(const Schedule &schedule, const vector<Batch> &batches, const Rules &rules);

int getExamStudentCount(const Batch &batch, const Course &course);
bool hasStudentConflict(const Batch &batch, const Course &a, const Course &b);
string enrollmentError(const map<string, ElectiveGroup> &groups, int batchSize, const vector<Course> &courses = {});
ScheduleAnalytics analyzeSchedule(const Schedule& schedule);
