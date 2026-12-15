#include <iostream>
#include <fstream>
#include <string>
#include "planner.hpp"
#include <algorithm>
#include <sstream>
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
    vector<Course> courses;
    ifstream file("data/courses.csv");
    string line;

    getline(file, line); 
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        Course course;
        string value;
        getline(ss, course.degree, ',');

        getline(ss, value, ',');
        course.semester = stoi(value);

        getline(ss, course.code, ',');
        getline(ss, course.name, ',');
        getline(ss, value, ',');
        course.creditHours = stoi(value);

        getline(ss, course.type);
        courses.push_back(course);
    }
    file.close();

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