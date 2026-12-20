#include "planner.hpp"
#include <algorithm>
#include <numeric>
#include <stdexcept>

int getPreparationGap(const Course &course, const Rules &rules)
{
    return rules.gaps.at(min(course.creditHours, 4));
}

// Choose a chronological subsequence of the feasible sessions. Reserve enough
// later sessions for every remaining course, even in a short examination period.
void creditWeighted(vector<Exam> &sessions, const Batch &batch, const Rules &rules)
{
    // The caller must offer at least one available session per course.
    if (sessions.size() < batch.courses.size())
        throw std::invalid_argument("Not enough sessions for " + batch.batchID);
    auto courses = batch.courses;
    stable_sort(courses.begin(), courses.end(), [&](const Course &a, const Course &b) {
        return make_pair(getPreparationGap(a, rules), a.creditHours)
             < make_pair(getPreparationGap(b, rules), b.creditHours);
    });
    // Use a temporary order only to choose dates. With default settings,
    // [1,3,3,3,4] becomes [3,3,3,1,4]. This lets the short paper share a day.
    auto targets = courses;
    auto regular = find_if(targets.begin(), targets.end(), [](const Course &c){return c.creditHours > 1;});
    auto longest = find_if(regular, targets.end(), [](const Course &c){return c.creditHours >= 4;});
    if (regular != targets.end() && regular == longest) ++longest;
    rotate(targets.begin(), regular, longest);

    vector<Exam> chosen;
    size_t begin = 0;
    for (size_t i = 0; i < courses.size(); ++i) {
        // Moving past this index would leave too few slots for the remaining exams.
        const size_t remaining = courses.size() - i;
        const size_t last = sessions.size() - remaining;
        size_t best = begin;
        if (i > 0) {
            int gap = getPreparationGap(targets[i], rules);
            auto target = chosen.back().date.addDays(gap ? gap + 1 : 0);
            while (best < last && sessions[best].date < target) ++best;
        }
        chosen.push_back(sessions[best]);
        begin = best + 1;
    }

    // Rank the actual breaks (weekends included) and pair them with course priorities.
    vector<size_t> order(chosen.size());
    iota(order.begin(), order.end(), 0);
    auto freeDays = [&](size_t i) {
        return i ? max<qint64>(0, chosen[i-1].date.daysTo(chosen[i].date)-1)
                 : rules.start.daysTo(chosen[i].date);
    };
    auto followsSameDayExam = [&](size_t i) {
        return i > 0 && chosen[i].date == chosen[i-1].date;
    };
    stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        if (freeDays(a) != freeDays(b)) return freeDays(a) < freeDays(b);
        // On a tie, give the second slot of a day to the shorter paper.
        return followsSameDayExam(a) && !followsSameDayExam(b);
    });
    for (size_t i=0; i<order.size(); ++i) chosen[order[i]].course = courses[i];
    sessions = std::move(chosen);
}
