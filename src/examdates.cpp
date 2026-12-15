#include "planner.hpp"
#include <stdexcept>

// QDate handles leap years, month boundaries and weekdays.
vector<Date> generateDates(const Rules &rules)
{
    if (!rules.start.isValid() || !rules.end.isValid() || rules.end < rules.start)
        throw runtime_error("Choose a valid start and end date.");

    vector<Date> dates;
    for (auto day = rules.start; day <= rules.end; day = day.addDays(1)) {
        if (day.dayOfWeek() == Qt::Saturday && rules.excludeSaturday) continue;
        if (day.dayOfWeek() == Qt::Sunday && rules.excludeSunday) continue;
        dates.push_back(day);
    }
    if (dates.empty()) throw runtime_error("The selected period has no examination days.");
    return dates;
}
