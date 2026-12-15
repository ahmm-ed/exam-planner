#include <iostream>
#include <fstream>
#include <string>
#include "planner.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
using namespace std;



vector<string> getDegrees(const vector<Course>& courses){
    vector<string> degrees;
    for (int i=0;i<courses.size();i++){
        bool exists = false;
        for (int j=0;j<degrees.size();j++){
            if (courses[i].degree == degrees[j]){
                exists = true;
                break;
            }
        }
        if (!exists) {
            degrees.push_back(courses[i].degree);
        }
    }
    return degrees;
}

vector<Course> getCourses(const vector<Course>& courses, string degree, int semester){
    vector<Course> selectedCourses;
    for (int i=0;i<courses.size();i++){
        if ((courses[i].degree == degree) && (courses[i].semester == semester) && courses[i].type == "Core") {
            selectedCourses.push_back(courses[i]);
        }
    }
    return selectedCourses;
}

vector<Course> getElectives(const vector<Course> & courses, string degree, int semester){
    vector<Course> selectedElectives;
    for (int i=0;i<courses.size();i++){
        if ((courses[i].degree == degree) && (courses[i].semester == semester) && (courses[i].type == "Elective")){
            selectedElectives.push_back(courses[i]);
        }
    }
    return selectedElectives;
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

vector<Classroom> loadClassrooms(){
    vector<Classroom> classrooms;
    ifstream file("data/classrooms.csv");
    string line;
    getline (file,line);
    while (getline(file,line)){

        if (line.empty()) continue;
        stringstream ss(line);
        string value;
        Classroom classroom;

        getline(ss, classroom.roomID, ',');
        getline(ss,value);
        classroom.capacity = stoi(value);
        classrooms.push_back(classroom);
    }
    return classrooms;
}

vector<Invigilator> loadInvigilators(){
    vector<Invigilator> invigilators;
    ifstream file ("data/invigilators.csv");
    string line;
    getline(file,line);
    while (getline(file,line)){
        if (line.empty()) continue;
        stringstream ss(line);
        string value;
        Invigilator invigilator;

        getline(ss,value,',');
        invigilator.ID = stoi(value);

        getline(ss,invigilator.name,',');
        getline(ss,value,',');
        invigilator.maxDuties = stoi(value);
        getline(ss,value);
        invigilator.isAvailable = (value == "true");
        invigilators.push_back(invigilator);
        
    }
    return invigilators;
}

bool isDuplicateBatch(const vector<Batch> &batches,string degree,int semester){

    for (int i =0;i<batches.size();i++){
        if ((batches[i].degree == degree) && (batches[i].semester == semester)){
            return true;
        }
    }
    return false;
}

void displayBatches(vector<Batch> batch){
    for(int i =0;i<batch.size();i++){
        cout<<"Batch"<< i<<": ";
        cout<<"degree: "<<batch[i].degree<<" ";
        cout<<"semester: "<<batch[i].semester<<" ";
        cout<<"students: "<<batch[i].studentCount<<endl;
        for(int j =0;i<batch[j].courses.size();j++){
            cout<<"Course"<< i<<": ";
            cout<<"code: "<< batch[i].courses[j].code<<" ";
            cout<<"name: "<<batch[i].courses[j].name<<" ";
            cout<<"credit hours: "<<batch[i].courses[j].creditHours<<endl;
        }
    cout<<"total courses for batch "<<i<<": "<<batch[i].courses.size();
    }
}