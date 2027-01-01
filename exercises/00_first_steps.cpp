// Exercise 0 — your first C++: variables, if, loops and text.
// New to programming? Start here. Real code: computeStars in src/game/SaveData.cpp
//
// A program starts at main(), at the bottom of this file. Each function has a
// type for its answer (int), a name, and its inputs in brackets.
#include "check.hpp"

#include <string>

// Example, already done: an `if` chooses between two answers.
int bigger(int a, int b) {
    if (a > b) return a;
    return b;
}

// TODO 1: one star for finishing, one more for no restarts, and one more for
// being faster than `par`. Start with `int stars = 1;` and use two ifs.
int countStars(int restarts, float seconds, float par) {
    (void)restarts; // these three lines only silence warnings: delete them
    (void)seconds;
    (void)par;
    return 0;
}

// TODO 2: add up 1 + 2 + ... + n with a `for` loop:
//     for (int i = 1; i <= n; ++i) { ... }
int sumTo(int n) {
    (void)n;
    return 0;
}

// TODO 3: how many 'T' (food) are in this row of a level? Loop over the
// letters with  for (char c : row)  and compare each one: c == 'T'
int countFood(const std::string& row) {
    (void)row;
    return 0;
}

int main() {
    check(bigger(3, 8) == 8, "the example works");
    check(countStars(0, 9.5f, 12.0f) == 3, "fast and no restarts: three stars");
    check(countStars(2, 9.5f, 12.0f) == 2, "fast, but with restarts: two");
    check(countStars(2, 30.0f, 12.0f) == 1, "just finishing: one");
    check(sumTo(4) == 10, "1 + 2 + 3 + 4 is 10");
    check(countFood("# P  T   T  F #") == 2, "two pieces of food in the row");
    check(countFood("") == 0, "an empty row has none");
    return finish();
}
