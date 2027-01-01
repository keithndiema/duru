// =============================================================================
//  core/FixedTimestep.hpp — the "fix your timestep" accumulator.
//
//  Problem: phones render at uneven rates (59.7 FPS, a 40 ms hiccup when a
//  notification arrives…). If physics used the raw frame time, jump heights
//  would change with the frame rate and our playthrough tests would be
//  meaningless.
//
//  Solution (Glenn Fiedler, "Fix Your Timestep!", 2004):
//    * the simulation ALWAYS advances in steps of exactly 1/60 s;
//    * real frame time is poured into an accumulator;
//    * we run as many whole steps as fit, and keep the remainder;
//    * the renderer blends the previous and current state by
//      alpha = remainder / step, so motion looks smooth at any refresh rate.
//
//  This class is pure logic, so it has unit tests (tests/test_core.cpp).
// =============================================================================
#pragma once

namespace lumbra {

class FixedTimestep {
public:
    explicit constexpr FixedTimestep(double stepSeconds = 1.0 / 60.0, int maxStepsPerFrame = 5)
        : step_(stepSeconds), maxSteps_(maxStepsPerFrame) {}

    /// Feed one frame's elapsed real time; returns how many fixed steps to run.
    /// Large hiccups are clamped (the "spiral of death" guard): if the phone
    /// freezes for a second, we drop time instead of simulating 60 steps at once.
    int advance(double frameSeconds) {
        if (frameSeconds < 0.0) frameSeconds = 0.0;
        if (frameSeconds > 0.25) frameSeconds = 0.25;
        accumulator_ += frameSeconds;
        int steps = 0;
        while (accumulator_ >= step_ && steps < maxSteps_) {
            accumulator_ -= step_;
            ++steps;
        }
        if (steps == maxSteps_ && accumulator_ >= step_) accumulator_ = 0.0; // drop backlog
        return steps;
    }

    /// Interpolation factor in [0,1) for rendering between two sim states.
    [[nodiscard]] constexpr float alpha() const { return static_cast<float>(accumulator_ / step_); }
    [[nodiscard]] constexpr float stepSeconds() const { return static_cast<float>(step_); }

    void reset() { accumulator_ = 0.0; }

private:
    double step_;
    int maxSteps_;
    double accumulator_ = 0.0;
};

} // namespace lumbra
