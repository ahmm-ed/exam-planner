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

vector <Course> selectElectives(vector<Course> getElectives()){
    vector<Course> electives = getElectives();
    if (electives.size()> 0){
        cout<<"Electives available! "<<endl;
        for (int i=0;i<electives.size();i++){
            cout<<"Elective "<<i<<": "<<electives[i].name;
        }
    }
}
vector<Batch> selectBatch(const vector<Course> &courseData,const vector<Batch> &batches){
    Batch batch;
    int choice;
    do {
        vector<string> degrees = getDegrees(courseData);
        for (int i=0;i<degrees.size();i++){
            cout<< i+1<<". "<<degrees[i]<< endl;
        }
    }
    do {
        cout<<"Select degree: ";
        cin>>choice;
    } while (choice<1 || choice> degrees.size());


}