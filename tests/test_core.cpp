// tests/test_core.cpp — the core layer: maths, timers, timestep, letterbox.
#include "doctest.h"

#include "core/Easing.hpp"
#include "core/FixedTimestep.hpp"
#include "core/Letterbox.hpp"
#include "core/MathUtil.hpp"
#include "core/Rect.hpp"
#include "core/Rng.hpp"
#include "core/StringUtil.hpp"
#include "core/Timer.hpp"

#include <algorithm>
#include <cmath>

using namespace lumbra;

TEST_CASE("Vec2 arithmetic and length") {
    constexpr Vec2 a{3, 4};
    static_assert((a + Vec2{1, 1}).x == 4.0f, "constexpr maths works at compile time");
    CHECK(a.length() == doctest::Approx(5.0f));
    CHECK(a.normalized().length() == doctest::Approx(1.0f));
    CHECK(Vec2{}.normalized() == Vec2{}); // no NaN for zero vectors
    CHECK(lerp(Vec2{0, 0}, Vec2{10, 20}, 0.5f) == Vec2{5, 10});
}

TEST_CASE("Rect overlap is strict: touching edges do not overlap") {
    const Rect a{0, 0, 10, 10};
    CHECK(a.overlaps({5, 5, 10, 10}));
    CHECK_FALSE(a.overlaps({10, 0, 10, 10})); // shares the right edge
    CHECK_FALSE(a.overlaps({0, 10, 10, 10})); // standing exactly on top
    CHECK(Rect::fromCorners({10, 10}, {0, 4}) == Rect{0, 4, 10, 6});
    CHECK(Rect::fromBottomCenter({50, 100}, 20, 40) == Rect{40, 60, 20, 40});
}

TEST_CASE("approach never overshoots; damp is frame-rate independent") {
    CHECK(approach(0.0f, 10.0f, 3.0f) == 3.0f);
    CHECK(approach(9.0f, 10.0f, 3.0f) == 10.0f);
    CHECK(approach(0.0f, -10.0f, 30.0f) == -10.0f);
    // One 1/30 s step ~= two 1/60 s steps.
    const float one = damp(0.0f, 100.0f, 5.0f, 1.0f / 30.0f);
    const float two = damp(damp(0.0f, 100.0f, 5.0f, 1.0f / 60.0f), 100.0f, 5.0f, 1.0f / 60.0f);
    CHECK(one == doctest::Approx(two).epsilon(0.001));
}

TEST_CASE("Countdown ticks to zero exactly once") {
    Countdown c;
    c.start(0.1f);
    CHECK(c.running());
    int fired = 0;
    for (int i = 0; i < 20; ++i)
        fired += c.tick(1.0f / 60.0f) ? 1 : 0;
    CHECK(fired == 1);
    CHECK_FALSE(c.running());
}

TEST_CASE("FixedTimestep runs whole steps and keeps the remainder") {
    FixedTimestep ts(1.0 / 60.0);
    CHECK(ts.advance(1.0 / 60.0) == 1);
    CHECK(ts.advance(0.5 / 60.0) == 0);
    CHECK(ts.alpha() == doctest::Approx(0.5f));
    CHECK(ts.advance(0.5 / 60.0) == 1); // remainder carried over
    // A 2-second freeze is clamped: never more than 5 steps in one frame.
    CHECK(ts.advance(2.0) <= 5);
}

TEST_CASE("Letterbox fits 1280x720 into any screen and maps touches back") {
    const auto wide = Letterbox::compute(1600, 720); // Samsung A05 landscape
    CHECK(wide.scale == doctest::Approx(1.0f));
    CHECK(wide.offset.x == doctest::Approx(160.0f)); // pillar-box bars
    CHECK(wide.toVirtual({160, 0}).x == doctest::Approx(0.0f));

    const auto fhd = Letterbox::compute(1920, 1080);
    CHECK(fhd.scale == doctest::Approx(1.5f));
    const Vec2 v = fhd.toVirtual(fhd.toScreen({640, 360}));
    CHECK(v.x == doctest::Approx(640.0f));
    CHECK(v.y == doctest::Approx(360.0f));
}

TEST_CASE("Rng is deterministic and in range") {
    Rng a(42);
    Rng b(42);
    for (int i = 0; i < 100; ++i) {
        const float x = a.next01();
        CHECK(x == b.next01());
        CHECK(x >= 0.0f);
        CHECK(x < 1.0f);
        const int k = a.rangeInt(3, 5);
        b.rangeInt(3, 5);
        CHECK(k >= 3);
        CHECK(k <= 5);
    }
    CHECK(hash01(3, 7) == hash01(3, 7));
}

TEST_CASE("Easing curves start at 0 and end at 1") {
    for (auto f :
         {ease::outCubic, ease::inOutSine, ease::outBack, ease::outElastic, ease::inOutCubic}) {
        CHECK(f(0.0f) == doctest::Approx(0.0f).epsilon(0.001));
        CHECK(f(1.0f) == doctest::Approx(1.0f).epsilon(0.001));
    }
}

TEST_CASE("String helpers") {
    CHECK(str::trim("  hi \r") == "hi");
    const auto lines = str::splitLines("a\r\nb\n\nc\n");
    REQUIRE(lines.size() == 4);
    CHECK(lines[2].empty());
    CHECK(str::parseFloat("2.5").value() == doctest::Approx(2.5f));
    CHECK_FALSE(str::parseFloat("2.5x").has_value());
    CHECK_FALSE(str::parseFloat("nan").has_value());
    CHECK_FALSE(str::parseFloat("inf").has_value());
    CHECK_FALSE(str::parseInt("99999999999").has_value());
    CHECK_FALSE(str::parseInt("").has_value());
}

#include "core/Synth.hpp"

TEST_CASE("Synthesised sounds are non-silent and within [-1, 1]") {
    for (int i = 0; i < static_cast<int>(synth::Effect::Count); ++i) {
        const auto b = synth::makeEffect(static_cast<synth::Effect>(i));
        REQUIRE_FALSE(b.empty());
        float peak = 0;
        for (float v : b)
            peak = std::max(peak, std::fabs(v));
        CHECK(peak > 0.1f);
        CHECK(peak <= 1.0f);
    }
}

TEST_CASE("The music loop is long enough and joins seamlessly") {
    const auto m = synth::makeMusicLoop();
    CHECK(m.size() > static_cast<std::size_t>(synth::kSampleRate * 20));
    // The jump from the last sample back to the first must look like any other
    // step between neighbouring samples inside the loop (i.e. no click).
    float maxStep = 0;
    for (std::size_t i = 1; i < m.size(); ++i)
        maxStep = std::max(maxStep, std::fabs(m[i] - m[i - 1]));
    CHECK(std::fabs(m.back() - m.front()) <= maxStep);
}
