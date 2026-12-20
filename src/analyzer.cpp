#include "planner.hpp"
#include <iostream>
#include <string>
#include <algorithm>
using namespace std;
ScheduleAnalytics analyzeSchedule(const Schedule& schedule){
  set<Date> dates;
  ScheduleAnalytics analytics;
  map<string, vector<Date>> batchDates;
  bool firstGap = true;
  int totalGap = 0;

  for (int i = 0; i<schedule.exams.size();i++){
    dates.insert(schedule.exams[i].date);
    batchDates[schedule.exams[i].batchID].push_back(schedule.exams[i].date);

  }
  for (auto& batch : batchDates){
    sort(batch.second.begin(),batch.second.end());
    for (int i =1;i<batch.second.size();i++){
      Date previous = batch.second[i-1];
      Date current = batch.second[i];
      int gap = previous.daysTo(current)-1;
      if (gap<0) gap = 0;
      if (gap>analytics.maxPrepGap) analytics.maxPrepGap = gap;
      if (gap<analytics.minPrepGap || firstGap) {
        analytics.minPrepGap = gap;
        firstGap = false;
      }
      analytics.gapCount++;
      totalGap += gap;
    }
  }
  if (analytics.gapCount > 0) {
    analytics.avgPrepGap = static_cast<double>(totalGap) / analytics.gapCount;
  }
  analytics.examDays = dates.size();
  analytics.examCount = schedule.exams.size();
  for (int i =0; i<schedule.exams.size();i++){
    for (int j =i+1;j<schedule.exams.size();j++){
      if ((schedule.exams[i].date == schedule.exams[j].date) && (schedule.exams[i].batchID == schedule.exams[j].batchID)) {
        analytics.sameDayPairs++;
      }
    }
  }
  return analytics;

}
