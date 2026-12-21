#include "planner.hpp"
#include <algorithm>

// A and B may have 30 students each in a batch of 40 if they overlap.
// If they share nobody, they need 60 different students. Check every set
// of mutually separate groups, skipping branches whose total already fits.
// Return the first set that would need more seats than the batch contains.
static string checkTotals(const map<string, ElectiveGroup> &groups,
                          const map<string,string> &titles, vector<string> candidates, int limit,
                          int total, const string &selected)
{
    int remaining = 0;
    for (const auto &code : candidates) remaining += groups.at(code).students;

    while (!candidates.empty() && total + remaining > limit) {
        const string code = candidates.back();
        candidates.pop_back();
        const auto &group = groups.at(code);
        remaining -= group.students;
        const int sum = total + group.students;
        const string names = selected.empty() ? titles.at(code) : selected + ", " + titles.at(code);
        if (sum > limit)
            return names + " require " + to_string(sum) + " different students, but the batch has "
                 + to_string(limit) + ". Check the counts or mark shared students.";

        vector<string> next;
        for (const auto &other : candidates)
            if (group.disjoint.count(other)) next.push_back(other);
        const auto error = checkTotals(groups, titles, next, limit, sum, names);
        if (!error.empty()) return error;
    }
    return {};
}

string enrollmentError(const map<string, ElectiveGroup> &groups, int batchSize, const vector<Course> &courses)
{
    if (batchSize < 1) return "Batch size must be positive.";
    map<string,string> titles;
    for (const auto &course : courses) titles[course.code]=course.name;
    vector<string> codes;
    for (const auto &[code, group] : groups) {
        if (!titles.count(code)) titles[code]=courses.empty() ? code : "unknown elective";
        if (group.students < 1 || group.students > batchSize)
            return "Invalid enrollment count for " + titles.at(code) + ".";
        for (const auto &other : group.shared) {
            auto it = groups.find(other);
            if (code == other || it == groups.end() || !it->second.shared.count(code) || group.disjoint.count(other))
                return "Invalid overlap information for " + titles.at(code) + ".";
        }
        for (const auto &other : group.disjoint) {
            auto it = groups.find(other);
            if (code == other || it == groups.end() || !it->second.disjoint.count(code))
                return "Invalid overlap information for " + titles.at(code) + ".";
        }
        codes.push_back(code);
    }
    // Check the largest groups first so an oversized combination is found early.
    sort(codes.begin(), codes.end(), [&](const string &a, const string &b) {
        return groups.at(a).students < groups.at(b).students;
    });
    return checkTotals(groups, titles, codes, batchSize, 0, "");
}
