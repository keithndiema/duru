// Exercise 3 — enum class and switch: Umbra's mind, made small.
// Real code: Umbra::update in src/game/Umbra.cpp
//
// Follow --sees paint--> Hunt --reaches it--> Eat --finished--> Follow
// Feeding sends it to Sleep from any state.
#include "check.hpp"

enum class State { Follow, Hunt, Eat, Sleep };
enum class Event { SeesPaint, ReachesPaint, FinishedEating, IsFed, WakesUp };

// TODO: return the next state. Use a `switch` on `now`. An event that means
// nothing in the current state leaves the state as it is.
State next(State now, Event e) {
    (void)e;
    return now;
}

int main() {
    check(next(State::Follow, Event::SeesPaint) == State::Hunt, "paint starts a hunt");
    check(next(State::Hunt, Event::ReachesPaint) == State::Eat, "then it eats");
    check(next(State::Eat, Event::FinishedEating) == State::Follow, "then it follows again");
    check(next(State::Eat, Event::IsFed) == State::Sleep, "a jackfruit works while it eats");
    check(next(State::Hunt, Event::IsFed) == State::Sleep, "...and while it hunts");
    check(next(State::Sleep, Event::WakesUp) == State::Follow, "it wakes up");
    check(next(State::Sleep, Event::SeesPaint) == State::Sleep, "asleep, it sees nothing");
    return finish();
}
