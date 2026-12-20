#include "planner.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace {
struct Bookings {
    set<string> rooms, staff;
};

struct Day {
    map<string, Bookings> slotsUsed;
    map<string,int> duties;
};

// Try an assignment on a copy of today's bookings, then commit only chosen slots.
bool assignResources(Exam &exam, int students, Day &day, map<string,int> &totals,
                     const vector<Classroom> &rooms, const vector<Invigilator> &staff,
                     const Rules &rules)
{
    auto &busy = day.slotsUsed[exam.slot.Time];
    const Classroom *room = nullptr;
    for (const auto &r : rooms)
        if (r.capacity >= students && !busy.rooms.count(r.roomID) &&
            (!room || r.capacity < room->capacity)) room = &r;
    if (!room) return false;

    const Invigilator *teacher = nullptr;
    for (const auto &person : staff) {
        if (!person.isAvailable || busy.staff.count(person.ID) ||
            day.duties[person.ID] >= min(person.maxDuties, rules.dutiesPerDay)) continue;
        if (!teacher || totals[person.ID] < totals[teacher->ID]) teacher = &person;
    }
    if (!teacher) return false;
    exam.students = students;
    exam.room = *room;
    exam.invigilator = *teacher;
    busy.rooms.insert(room->roomID);
    busy.staff.insert(teacher->ID);
    ++day.duties[teacher->ID];
    ++totals[teacher->ID];
    return true;
}
}

int getExamStudentCount(const Batch &batch, const Course &course)
{
    auto it=batch.groups.find(course.code);
    if (course.type!="Elective" || it==batch.groups.end()) return batch.studentCount;
    return it->second.students;
}

bool hasStudentConflict(const Batch &batch, const Course &a, const Course &b)
{
    if (a.type!="Elective" || b.type!="Elective" || a.code==b.code) return true;
    auto x=batch.groups.find(a.code), y=batch.groups.find(b.code);
    if (x==batch.groups.end() || y==batch.groups.end()) return true;
    return x->second.students+y->second.students>batch.studentCount ||
           !x->second.disjoint.count(b.code) || !y->second.disjoint.count(a.code);
}

namespace {
// Both fixed sessions share a day when the daily limit is one.
bool compatible(const Batch &batch, const Exam &candidate, const vector<Exam> &placed,
                const Rules &rules)
{
    int seats=candidate.students;
    for (const auto &other : placed) {
        if (other.batchID!=batch.batchID || other.date!=candidate.date) continue;
        const bool simultaneous=other.slot.Time==candidate.slot.Time;
        if (simultaneous) seats+=other.students;
        if ((simultaneous || rules.examsPerDay==1) &&
            hasStudentConflict(batch,candidate.course,other.course)) return false;
    }
    return seats<=batch.studentCount;
}

// A short break only affects a student who could sit both exams. Count
// weekends as preparation days and favor parallel groups when scores tie.
int placementCost(const Batch &batch, const Exam &exam, const vector<Exam> &placed,
                  const Rules &rules)
{
    int cost=0;
    bool parallel=false;
    for (const auto &other : placed) {
        if (other.batchID!=batch.batchID) continue;
        if (!hasStudentConflict(batch,exam.course,other.course)) {
            if (exam.date==other.date && exam.slot.Time==other.slot.Time) parallel=true;
            continue;
        }
        bool later=tie(exam.date,exam.slot.Time)>tie(other.date,other.slot.Time);
        const auto &next=later ? exam.course : other.course;
        int distance=abs(int(exam.date.daysTo(other.date)));
        int missing=max(0,getPreparationGap(next,rules)-max(0,distance-1));
        cost+=missing*next.creditHours*10;
        if (distance==0 && getPreparationGap(next,rules)>0) cost+=10;
    }
    return cost+(parallel ? 0 : 1);
}

bool placeElectives(const Batch &batch, vector<Course> electives, Schedule &result,
                    const vector<Date> &dates, map<Date,Day> &bookings, map<string,int> &totals,
                    const vector<Classroom> &rooms, const vector<Invigilator> &staff, const Rules &rules)
{
    stable_sort(electives.begin(),electives.end(),[&](const Course &a,const Course &b) {
        return make_pair(getPreparationGap(a,rules),getExamStudentCount(batch,a)) >
               make_pair(getPreparationGap(b,rules),getExamStudentCount(batch,b));
    });
    for (const auto &course : electives) {
        Exam best{};
        int lowest=numeric_limits<int>::max();
        for (const auto &date : dates) {
            for (const auto *period : {"AM","PM"}) {
                Exam exam{course,batch.batchID,date,{period},{},{},getExamStudentCount(batch,course)};
                if (!compatible(batch,exam,result.exams,rules)) continue;
                int cost=placementCost(batch,exam,result.exams,rules);
                if (cost>=lowest) continue;
                auto day=bookings[date];
                auto counts=totals;
                if (!assignResources(exam,exam.students,day,counts,rooms,staff,rules)) continue;
                best=exam;
                lowest=cost;
            }
            if (lowest==0) break;
        }
        if (!best.date.isValid()) return false;
        if (!assignResources(best,best.students,bookings[best.date],totals,rooms,staff,rules)) return false;
        result.exams.push_back(best);
    }
    return true;
}
}

void validateSchedule(const Schedule &schedule, const vector<Batch> &batches, const Rules &rules)
{
    map<pair<string,string>,int> required;
    map<string,const Batch*> byID;
    map<Date,Day> days;
    vector<Exam> checked;
    for (const auto &batch : batches) {
        byID[batch.batchID]=&batch;
        for (const auto &c : batch.courses) ++required[{batch.batchID,c.code}];
    }
    for (const auto &exam : schedule.exams) {
        auto &day=days[exam.date];
        auto &slot=day.slotsUsed[exam.slot.Time];
        const auto &person=exam.invigilator;
        const Batch &batch=*byID.at(exam.batchID);
        // Validate the finished schedule independently of how the algorithm built it.
        // Each booking is recorded once. A failed insertion means a double booking.
        const string context = exam.batchID + " " + exam.course.code + ": ";
        if (exam.date < rules.start || exam.date > rules.end ||
            (rules.excludeSaturday && exam.date.dayOfWeek()==Qt::Saturday) ||
            (rules.excludeSunday && exam.date.dayOfWeek()==Qt::Sunday))
            throw runtime_error(context + "invalid exam date.");
        if (!compatible(batch,exam,checked,rules))
            throw runtime_error(context + "student scheduling conflict.");
        if (exam.students!=getExamStudentCount(batch,exam.course) || exam.students<1)
            throw runtime_error(context + "incorrect student count.");
        if (exam.room.capacity < exam.students || !slot.rooms.insert(exam.room.roomID).second)
            throw runtime_error(context + "room too small or already booked.");
        if (!person.isAvailable || !slot.staff.insert(person.ID).second)
            throw runtime_error(context + "invigilator unavailable or already booked.");

        const int dailyLimit = min(person.maxDuties, rules.dutiesPerDay);
        if (++day.duties[person.ID] > dailyLimit)
            throw runtime_error(context + "invigilator daily limit exceeded.");
        if (--required[{exam.batchID,exam.course.code}] < 0)
            throw runtime_error(context + "unexpected or duplicate exam.");
        checked.push_back(exam);
    }
    for (const auto &entry : required)
        if (entry.second) throw runtime_error("Missing examination for " + entry.first.first);
}

// Explore each day on a copy. Credit-Weighted Scheduling selects a subset of these
// sessions, so this pass must not reserve real rooms or count real duties.
static vector<Exam> freeSessions(const Batch &batch, const vector<Date> &dates,
                                 const map<Date,Day> &bookings, const map<string,int> &totals,
                                 const vector<Classroom> &rooms, const vector<Invigilator> &staff,
                                 const Rules &rules)
{
    vector<Exam> candidates;
    for (const auto &date : dates) {
        auto existing=bookings.find(date);
        Day day=existing==bookings.end() ? Day{} : existing->second;
        auto provisional=totals;
        int count=0;
        for (const auto *period : {"AM","PM"}) {
            Exam exam{};
            exam.date=date;
            exam.batchID=batch.batchID;
            exam.slot.Time=period;
            if (!assignResources(exam,batch.studentCount,day,provisional,rooms,staff,rules)) continue;
            candidates.push_back(exam);
            if (++count==rules.examsPerDay) break;
        }
    }
    return candidates;
}

Schedule generateSchedule(vector<Batch> batches, const vector<Classroom> &rooms,
                          const vector<Invigilator> &staff, const Rules &rules)
{
    const auto dates = generateDates(rules);
    if (batches.empty()) throw runtime_error("Add a batch first.");
    stable_sort(batches.begin(), batches.end(), [](const Batch &a, const Batch &b){
        return a.studentCount > b.studentCount;
    });
    for (const auto &b : batches) {
        if (b.courses.empty()) throw runtime_error("No courses selected for " + b.batchID);
        for (const auto &c : b.courses) {
            const int students=getExamStudentCount(b,c);
            if (students<1 || students>b.studentCount) throw runtime_error("Invalid enrollment: "+c.code);
            if (none_of(rooms.begin(),rooms.end(),[&](const Classroom &r){return r.capacity>=students;}))
                throw runtime_error("No single room fits " + b.batchID + " " + c.code + ".");
        }
    }

    // A different batch order can resolve conflicts in a tight date range.
    string failed;
    for (size_t attempt=0; attempt<batches.size(); ++attempt) {
        Schedule result;
        map<Date,Day> bookings;
        map<string,int> totals;
        failed.clear();
        for (const auto &b : batches) {
            Batch core=b;
            core.courses.clear();
            vector<Course> electives;
            for (const auto &c : b.courses)
                (c.type=="Elective" ? electives : core.courses).push_back(c);
            auto candidates=freeSessions(b,dates,bookings,totals,rooms,staff,rules);
            if (candidates.size() < core.courses.size()) { failed=b.batchID; break; }
            creditWeighted(candidates,core,rules);
            for (auto exam : candidates) {
                auto &day = bookings[exam.date];
                // Rebalance duties using only confirmed exams.
                if (!assignResources(exam,b.studentCount,day,totals,rooms,staff,rules)) {
                    failed=b.batchID;
                    break;
                }
                result.exams.push_back(exam);
            }
            if (!failed.empty()) break;
            if (!placeElectives(b,electives,result,dates,bookings,totals,rooms,staff,rules)) {
                failed=b.batchID;
                break;
            }
        }
        if (failed.empty()) {
            stable_sort(result.exams.begin(),result.exams.end(),[](const Exam &a,const Exam &b){
                return tie(a.date,a.slot.Time)<tie(b.date,b.slot.Time);
            });
            validateSchedule(result,batches,rules);
            return result;
        }
        rotate(batches.begin(),batches.begin()+1,batches.end());
    }
    throw runtime_error("Could not place all exams for " + failed +
                        ". Extend the date range or check room and staff limits.");
}
