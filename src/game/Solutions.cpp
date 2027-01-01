// =============================================================================
//  game/Solutions.cpp — how the robot player finishes each level.
//
//  Read one beside its level file: it is a list of steps in plain words. The same
//  scripts prove in the tests that no level is impossible. Your level needs one.
// =============================================================================
#include "game/Solutions.hpp"

#include <cmath>

namespace lumbra::script {

namespace {
constexpr float T = tuning::kTile;

std::function<bool(const World&)> platformAtLeft(int i) {
    return [i](const World& w) {
        const auto& p = w.platforms()[static_cast<std::size_t>(i)];
        return p.rect.x <= p.minX + 2.0f;
    };
}
std::function<bool(const World&)> platformAtRight(int i) {
    return [i](const World& w) {
        const auto& p = w.platforms()[static_cast<std::size_t>(i)];
        return p.rect.x >= p.maxX - 2.0f;
    };
}
bool gateFullyOpen(const World& w) {
    return w.gateOpen() >= 1.0f;
}
/// "At most n barriers are left": Umbra has eaten its way through the others.
std::function<bool(const World&)> barriersLeft(int n) {
    return [n](const World& w) {
        int left = 0;
        for (const auto& b : w.blocks())
            left += b.barrier ? 1 : 0;
        return left <= n;
    };
}
} // namespace

bool umbraSettled(const World& w) {
    const auto& k = w.umbra();
    if (!k || k->state() != UmbraState::Follow) return false;
    const Vec2 kato = w.player().body.box.center();
    const float wantX = kato.x - static_cast<float>(w.player().facing) * tuning::kUmbraFollowDX;
    return std::fabs(k->center().x - wantX) < 6.0f && w.canFeed();
}

bool umbraLanded(const World& w) {
    return w.umbra() && w.umbra()->asleep() && w.umbra()->body().onGround;
}

float umbraX(const World& w) {
    return w.umbra() ? w.umbra()->center().x : 0.0f;
}

std::optional<Script> solutionFor(const std::string& file) {
    if (file == "01_first_harvest.txt")
        return Script{
            WalkTo{tileX(5)},
            JumpTo{tileX(8), 14, {}},       // hop onto the bump: food
            RunJump{15 * T - 14, 1, 20, 8}, // leap the pit
            RunJump{26 * T - 50, 1, 20, 8}, // up the step: more food
            WalkTo{tileX(33)},
        };
    if (file == "02_first_colours.txt")
        return Script{
            WalkTo{tileX(9)},
            Paint{tiles(11, 11, 2, 1)}, // a 2x1 step against the wall
            RunJump{10 * T + 10, 1, 20, 4},
            JumpTo{tileX(13.5f), 20, {}},
            WalkTo{tileX(26)},
        };
    if (file == "03_the_smoke.txt")
        return Script{
            WalkTo{tileX(10)},
            Paint{{11 * T, 12 * T, 7 * T, 24}}, // a thin bridge, soon to be
                                                // eaten
            WalkTo{tileX(25)},
            Paint{{26 * T, 12 * T, 6 * T, 24}},
            WalkTo{tileX(38)},
        };
    if (file == "04_falling_behind.txt")
        return Script{
            WalkTo{tileX(13), 4.0f}, // the only way is past Mzee Okello: Umbra grows
            Paint{{14 * T, 12 * T, 6 * T, 24}},
            WalkTo{tileX(27), 4.0f}, // no time to stop: a large Umbra eats fast
            Paint{{28 * T, 12 * T, 6 * T, 24}},
            WalkTo{tileX(39)},
        };
    if (file == "05_kind_words.txt")
        return Script{
            WalkTo{tileX(7)},                    // Mukisa listens: Umbra becomes small
            RunJump{8 * T, 1, 20, 0},            // over Apio, who only means well
            WalkTo{tileX(13)},                   //
            Paint{{15 * T, 12 * T - 24, T, 24}}, // a slab on the plate, safe from a small Umbra
            Jump{1, 14, 10},
            RunJump{22 * T - 30, 1, 14, 4},
            RunJump{28 * T - 30, 1, 14, 4},
            WalkTo{tileX(46)},
        };
    if (file == "06_heavy_heart.txt")
        return Script{
            WalkTo{tileX(11), 3.0f},
            Hold{0.1f, false, 1}, // face right, so Umbra floats over the plate
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded},
            WaitUntil{gateFullyOpen},
            WalkTo{tileX(22)},
            JumpTo{tileX(24.5f), 14, {}}, // up to the ledge
            WaitUntil{platformAtRight(0)},
            WaitUntil{platformAtLeft(0)},
            Hold{1, false, 22},
            WaitUntil{platformAtRight(0)},
            WalkTo{tileX(45)},
        };
    if (file == "07_its_appetite.txt")
        return Script{
            WalkTo{tileX(7), 4.0f},
            Paint{{8 * T, 12 * T, 5 * T, 24}},
            WalkTo{tileX(16.5f)},                      // Umbra ate the bridge, so it is full: wait
            WaitUntil{barriersLeft(0), 0.0f, 60 * 20}, // hungry again, it eats the way open
            WalkTo{tileX(28)},
            Hold{0.1f, false, 1},
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded},
            JumpTo{0, 20, umbraX},
            JumpTo{tileX(29.5f), 20, {}},
            WalkTo{tileX(40)},
        };
    if (file == "08_yours_to_build.txt") // KEITH: replace this with your level's solution
        return Script{WalkTo{tileX(26)}};
    if (file == "09_its_full_weight.txt")
        return Script{
            WalkTo{tileX(12), 4.0f},
            Paint{{13 * T, 12 * T, 8 * T, 24}}, // a glowing bridge in the dark
            WalkTo{tileX(35.2f), 3.0f},         // past Mzee Okello: this time, on purpose
            Hold{0.1f, false, 1},
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded}, // large and asleep: heavy enough
            WaitUntil{gateFullyOpen},
            WalkTo{tileX(48)},
        };
    if (file == "10_together.txt")
        return Script{
            WalkTo{tileX(8), 4.0f},
            Paint{{9 * T, 12 * T, 6 * T, 24}}, // a large Umbra: run
            WalkTo{tileX(23.5f)},              // Mukisa listens on the way: medium
            WaitUntil{barriersLeft(1), 0.0f, 60 * 20},
            WalkTo{tileX(32)},
            Hold{0.1f, false, 1},
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded},
            JumpTo{0, 20, umbraX},
            JumpTo{tileX(33.5f), 20, {}},
            WalkTo{tileX(37.5f)},
            WaitUntil{barriersLeft(0), 0.0f, 60 * 30}, // it wakes hungry and clears the way
            WalkTo{tileX(45)},                         // Wanjala listens: small, so paint is safe
            Paint{{47 * T, 12 * T - 24, T, 24}},
            Jump{1, 14, 10},
            WalkTo{tileX(70)},
        };
    return std::nullopt;
}

} // namespace lumbra::script
