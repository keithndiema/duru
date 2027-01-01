// Exercise 9 — find the bugs. Nothing here is unfinished: it is WRONG.
//
// Every function compiles, and every one has one mistake that C++ programmers
// really make. Do not rewrite them. Find the one thing to change.
//
// Tools: read the compiler's warnings (two of them point at bugs), read the
// failing check, add  std::cout << i << '\n';  lines, or step
// through with a debugger:  gdb build/exercise
// (then: break total, run, next, print i)
#include "check.hpp"

#include <cstddef>
#include <string>
#include <vector>

// Bug 1: one number is never counted.
int total(const std::vector<int>& food) {
    int sum = 0;
    for (std::size_t i = 1; i < food.size(); ++i)
        sum += food[i];
    return sum;
}

// Bug 2: the caller's ink never changes.
void refill(float ink, float amount) {
    ink += amount;
}

// Bug 3: the answer is always 0 or 1. What does / do with two ints?
float fractionEaten(int bites, int bitesNeeded) {
    return static_cast<float>(bites / bitesNeeded);
}

// Bug 4: it is awake when it should be asleep, and asleep when it should not be.
bool isAsleep(int state) {
    const int sleeping = 3;
    bool answer = false;
    if (state - sleeping) answer = true;
    return answer;
}

// Bug 5: the blocks come back unchanged. What is `b` in this loop?
void ageAll(std::vector<float>& ages, float dt) {
    for (float b : ages)
        b += dt;
}

int main() {
    check(total({5, 1, 1}) == 7, "1: all the food is counted");
    float ink = 1.0f;
    refill(ink, 2.0f);
    check(ink == 3.0f, "2: refilling changes the real ink");
    check(fractionEaten(1, 4) == 0.25f, "3: one bite of four is a quarter");
    check(isAsleep(3) && !isAsleep(0), "4: only state 3 is asleep");
    std::vector<float> ages{0.0f, 1.0f};
    ageAll(ages, 0.5f);
    check(ages[0] == 0.5f && ages[1] == 1.5f, "5: every block gets older");
    return finish();
}
