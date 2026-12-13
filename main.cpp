#include <iostream>
#include <fstream>
#include "planner.hpp"

using namespace std;
int main () {
    vector<Course> courses = loadCourses();
    for (int i =0;i<courses.size();i++){
        cout<<courses[i].code<<" "<< courses[i].name<< " " << courses[i].creditHours<<endl;
    }
}