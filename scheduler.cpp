#include "planner.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace {
struct Bookings {
    set<string> rooms, staff, batches;
};

struct Day {
    map<string, Bookings> slotsUsed;
    map<string,int> duties, exams;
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
    exam.room = *room;
    exam.invigilator = *teacher;
    busy.rooms.insert(room->roomID);
    busy.staff.insert(teacher->ID);
    ++day.duties[teacher->ID];
    ++totals[teacher->ID];
    return true;
}
}

void validateSchedule(const Schedule &schedule, const vector<Batch> &batches, const Rules &rules)
{
    map<pair<string,string>,int> required;
    map<string,int> sizes;
    map<Date,Day> days;
    for (const auto &batch : batches) {
        sizes[batch.batchID] = batch.studentCount;
        for (const auto &c : batch.courses) ++required[{batch.batchID,c.code}];
    }
    for (const auto &exam : schedule.exams) {
        auto &day = days[exam.date];
        auto &slot = day.slotsUsed[exam.slot.Time];
        const auto &person = exam.invigilator;
        if (exam.date < rules.start || exam.date > rules.end ||
            (rules.excludeSaturday && exam.date.dayOfWeek()==6) ||
            (rules.excludeSunday && exam.date.dayOfWeek()==7) ||
            !slot.batches.insert(exam.batchID).second ||
            !slot.rooms.insert(exam.room.roomID).second ||
            !slot.staff.insert(person.ID).second || !person.isAvailable ||
            exam.room.capacity < sizes[exam.batchID] ||
            ++day.duties[person.ID] > min(person.maxDuties, rules.dutiesPerDay) ||
            ++day.exams[exam.batchID] > rules.examsPerDay ||
            --required[{exam.batchID,exam.course.code}] < 0)
            throw runtime_error("Conflicting examination assignment for " + exam.batchID);
    }
    for (const auto &entry : required)
        if (entry.second) throw runtime_error("Missing examination for " + entry.first.first);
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
        if (none_of(rooms.begin(),rooms.end(),[&](const Classroom &r){return r.capacity>=b.studentCount;}))
            throw runtime_error("No single room fits " + b.batchID + ".");
    }

    // A different batch order can resolve conflicts in a tight date range.
    string failed;
    for (size_t attempt=0; attempt<batches.size(); ++attempt) {
        Schedule result;
        map<Date,Day> bookings;
        map<string,int> totals;
        failed.clear();
        for (const auto &b : batches) {
            vector<Exam> candidates;
            for (const auto &date : dates) {
                auto day = bookings[date];
                auto provisional = totals;
                int count = 0;
                for (const auto *period : {"AM","PM"}) {
                    Exam exam{};
                    exam.date = date;
                    exam.batchID = b.batchID;
                    exam.slot.Time = period;
                    if (!assignResources(exam,b.studentCount,day,provisional,rooms,staff,rules)) continue;
                    candidates.push_back(exam);
                    if (++count == rules.examsPerDay) break;
                }
            }
            if (candidates.size() < b.courses.size()) { failed=b.batchID; break; }
            mostGaps(candidates,b,rules);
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
