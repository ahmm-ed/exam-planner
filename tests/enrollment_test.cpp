#include "planner.hpp"
#include <cstdlib>

using Groups = map<string, ElectiveGroup>;
static void check(const char *name, const Groups &groups, bool expected)
{
    auto message = enrollmentError(groups, 60);
    if (message.empty() != expected) {
        cerr << name << " failed. " << message << '\n';
        exit(EXIT_FAILURE);
    }
}

int main()
{
    check("No electives", {}, true);
    check("Overlapping groups", {{"A",{50,{}}},{"B",{50,{}}}}, true);
    check("Zero enrollment", {{"A",{0,{}}}}, false);
    check("Oversized group", {{"A",{61,{}}}}, false);
    check("Unknown course", {{"A",{10,{"Z"}}}}, false);
    check("Self conflict", {{"A",{10,{"A"}}}}, false);
    check("Asymmetric pair", {{"A",{10,{"B"}}},{"B",{20,{}}}}, false);
    check("Oversized pair", {{"A",{31,{"B"}}},{"B",{30,{"A"}}}}, false);

    Groups three = {{"A",{25,{"B","C"}}},{"B",{25,{"A","C"}}},{"C",{25,{"A","B"}}}};
    check("Three pairs fit but 75 distinct students do not", three, false);
    three["C"].students = 10;
    check("Exactly 60 distinct students", three, true);
    three["C"].students = 25;
    three["D"] = {50,{}};
    check("Invalid subset among overlapping options", three, false);
    three["A"].disjoint.erase("C");
    three["C"].disjoint.erase("A");
    check("A and C may share students", three, true);

    Groups four;
    for (string code : {"A","B","C","D"}) {
        four[code] = {16,{"A","B","C","D"}};
        four[code].disjoint.erase(code);
    }
    check("All triples fit but four groups exceed 60", four, false);
    check("Two independent elective pairs",
        {{"A",{35,{"B"}}},{"B",{25,{"A"}}},{"C",{40,{"D"}}},{"D",{20,{"C"}}}}, true);
    return EXIT_SUCCESS;
}
