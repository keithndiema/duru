// Exercise 2 — a class with private data.
// Real code: Countdown in src/core/Timer.hpp (do this first, then compare)
//
// Nobody outside can set `remaining_` by mistake: they must use the functions.
#include "check.hpp"

class Countdown {
public:
    // TODO 1: start counting down from `seconds`.
    void start(float seconds) { (void)seconds; }

    // TODO 2: take `dt` seconds away, but never go below zero.
    void tick(float dt) { (void)dt; }

    // TODO 3: is there time left? Why can this function be `const`?
    bool running() const { return false; }

    float remaining() const { return remaining_; }

private:
    float remaining_ = 0.0f;
};

int main() {
    Countdown sleep;
    check(!sleep.running(), "a new countdown is not running");
    sleep.start(1.0f);
    check(sleep.running(), "start() makes it run");
    sleep.tick(0.25f);
    check(sleep.remaining() == 0.75f, "tick() takes time away");
    sleep.tick(5.0f);
    check(sleep.remaining() == 0.0f && !sleep.running(), "it stops at zero, never below");
    return finish();
}
