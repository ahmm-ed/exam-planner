#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#pragma once
using namespace std;



#include <QDate>
#include <array>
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

#include <map>
#include <set>

// Missing overlap information is treated conservatively.
struct ElectiveGroup {
    int students = 0;
    set<string> disjoint;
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

struct Exam {
    Course course;
    string batchID;
    Date date;
    TimeSlot slot;
    Classroom room;
    Invigilator invigilator;
    int students = 0;
};

struct Schedule {
    vector<Exam> exams;
};

int const maxBatches = 6;
int const daysinMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
int const maxSlots = 2;
int const examsPerBatchPerDay = 2;

const int PREPARATION_GAPS[5] = {
    0, // 0 credit hours (unused)
    0, // 1 credit hour
    1, // 2 credit hours
    1, // 3 credit hours
    3  // 4 credit hours
};

const char AM_START[] = "09:00";
const char AM_END[]   = "12:00";

const char PM_START[] = "14:00";
const char PM_END[]   = "17:00";

vector<Course> loadCourses();
vector<Classroom> loadClassrooms();
vector<Invigilator> loadInvigilators();

vector<string> getDegrees(const vector<Course>& courses);

vector<int> getSemesters(const vector<Course>& courses, string degree);

vector<Course> getCourses(const vector<Course>& courses, string degree, int semester);

vector<Course> getElectives(const vector<Course>& courses, string degree, int semester);

bool isDuplicateBatch(const vector<Batch>& batches, string degree, int semester);
struct Rules {
    QDate start, end;
    bool excludeSaturday, excludeSunday;
    int examsPerDay, dutiesPerDay;
    array<int, 5> gaps;
};

vector<Date> generateDates(const Rules &rules);
int getPreparationGap(const Course &course, const Rules &rules);
void mostGaps(vector<Exam> &sessions, const Batch &batch, const Rules &rules);
Schedule generateSchedule(vector<Batch> batches, const vector<Classroom> &rooms,
                          const vector<Invigilator> &staff, const Rules &rules);
void validateSchedule(const Schedule &schedule, const vector<Batch> &batches, const Rules &rules);

int getExamStudentCount(const Batch &batch, const Course &course);
bool hasStudentConflict(const Batch &batch, const Course &a, const Course &b);
string enrollmentError(const map<string, ElectiveGroup> &groups, int batchSize);
