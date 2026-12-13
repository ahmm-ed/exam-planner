#include <iostream>
#include <fstream>
#include "planner.hpp"
#include <data.cpp>

using namespace std;
int main () {
    vector<Course> courses = loadCourses();
    for (int i =0;i<courses.size();i++){
        cout<<courses[i].code<<" "<< courses[i].name<< " " << courses[i].creditHours<<endl;
    }
}

vector<Course> selectElectives(const vector<Course>& electives) {
    vector<Course> selectedElectives;
    int count, choice;

    if (electives.empty()) {
        return selectedElectives;
    }


    cout << "Available Electives:" << endl;

    for (int i = 0; i < electives.size(); i++) {
        cout << i + 1 << ". " << electives[i].name
             << " (" << electives[i].creditHours << " CH)" << endl;
    }


    do {
        cout << "Enter number of electives: ";
        cin >> count;
    } while (count < 0 || count > electives.size());

    while (selectedElectives.size() < count) {

        cout << "Select elective " << selectedElectives.size() + 1 << ": ";
        cin >> choice;

        if (choice < 1 || choice > electives.size()) {
            cout << "Invalid choice!" << endl;
            continue;
        }


        bool exists = false;

        for (int i = 0; i < selectedElectives.size(); i++) {
            if (selectedElectives[i].code == electives[choice - 1].code) {
                exists = true;
                break;
            }
        }


        if (!exists) {
            selectedElectives.push_back(electives[choice - 1]);
        }
        else {
            cout << "Elective already selected!" << endl;
        }
    }

    return selectedElectives;
}

Batch selectBatch(const vector<Course>& courses,
                  const vector<Batch>& batches) {

    Batch batch;
    int choice;

    do {

        vector<string> degrees = getDegrees(courses);

        for (int i = 0; i < degrees.size(); i++) {
            cout << i + 1 << ". " << degrees[i] << endl;
        }
        do {
            cout << "Select degree: ";
            cin >> choice;
        } while (choice < 1 || choice > degrees.size());
        batch.degree = degrees[choice - 1];

        vector<int> semesters = getSemesters(courses, batch.degree);

        for (int i = 0; i < semesters.size(); i++) {
            cout << i + 1 << ". Semester " << semesters[i] << endl;
        }


        do {
            cout << "Select semester: ";
            cin >> choice;
        } while (choice < 1 || choice > semesters.size());

        batch.semester = semesters[choice - 1];

        if (!isDuplicateBatch(batches, batch.degree, batch.semester)) {
            break;
        }

        cout << "Batch already selected. Try again." << endl;

    } while (true);
    batch.batchID = batch.degree + "-" + to_string(batch.semester);


    do {
        cout << "Enter student count: ";
        cin >> batch.studentCount;
    } while (batch.studentCount <= 0);

    batch.courses = getCourses(courses, batch.degree, batch.semester);

    vector<Course> availableElectives =
        getElectives(courses, batch.degree, batch.semester);


    if (!availableElectives.empty()) {

        vector<Course> selectedElectives =
            selectElectives(availableElectives);


        for (int i = 0; i < selectedElectives.size(); i++) {
            batch.courses.push_back(selectedElectives[i]);
        }
    }

    // Return the completed batch
    return batch;
}