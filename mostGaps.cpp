#include "planner.hpp"
#include <algorithm>
#include <numeric>

int getPreparationGap(const Course &course, const Rules &rules)
{
    return rules.gaps.at(min(course.creditHours, 4));
}

// Choose a chronological subsequence of the feasible sessions. Reserve enough
// later sessions for every remaining course, even in a short examination period.
void mostGaps(vector<Exam> &sessions, const Batch &batch, const Rules &rules)
{
    auto courses = batch.courses;
    stable_sort(courses.begin(), courses.end(), [&](const Course &a, const Course &b) {
        return make_pair(getPreparationGap(a, rules), a.creditHours)
             < make_pair(getPreparationGap(b, rules), b.creditHours);
    });
    // Put short papers after regular papers and reserve the longest breaks for last.
    auto targets = courses;
    auto regular = find_if(targets.begin(), targets.end(), [](const Course &c){return c.creditHours > 1;});
    auto longest = find_if(regular, targets.end(), [](const Course &c){return c.creditHours >= 4;});
    if (regular != targets.end() && regular == longest) ++longest;
    rotate(targets.begin(), regular, longest);

    vector<Exam> chosen;
    size_t begin = 0;
    for (size_t i = 0; i < courses.size(); ++i) {
        size_t last = sessions.size() - (courses.size() - i);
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
    stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        if (freeDays(a) != freeDays(b)) return freeDays(a) < freeDays(b);
        return a > 0 && chosen[a].date == chosen[a-1].date &&
               !(b > 0 && chosen[b].date == chosen[b-1].date);
    });
    for (size_t i=0; i<order.size(); ++i) chosen[order[i]].course = courses[i];
    sessions = std::move(chosen);
}
