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
bool umbraFull(const World& w) {
    return w.umbra() && w.umbra()->full() && w.umbra()->state() == UmbraState::Follow;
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
    if (file == "01_first_light.txt")
        return Script{
            WalkTo{tileX(7.5f)},
            JumpTo{tileX(9.5f), 14, {}}, // hop onto the bump: a tuber
            WalkTo{tileX(11)},
            RunJump{14 * T - 14, 1, 20, 8}, // leap the pit
            RunJump{21 * T - 50, 1, 20, 8}, // up the step
            WalkTo{tileX(30)},
        };
    if (file == "02_first_stroke.txt")
        return Script{
            WalkTo{tileX(9)},
            Paint{tiles(11, 11, 2, 1)}, // a 2x1 step against the wall
            RunJump{10 * T + 10, 1, 20, 4},
            JumpTo{tileX(13.5f), 20, {}},
            WalkTo{tileX(26)},
        };
    if (file == "03_hungry_shadow.txt")
        return Script{
            WalkTo{tileX(9)},
            Paint{{10 * T, 12 * T, 8 * T, 24}}, // thin bridge over the thorns
            WalkTo{tileX(24.5f)},               // across (a tuber on the way), onto the trapdoor
            WaitUntil{umbraFull},               // it ate the bridge: now it is full
            Paint{{27 * T, 12 * T - 24, 2 * T, 24}}, // a slab at the near end of the thorn field
            WaitUntil{gateFullyOpen}, // ...dragged onto the plate: the trapdoor opens
            WaitGrounded{},           // drop into the passage below
            WalkTo{tileX(38)},        // a tuber, then Nakato
        };
    if (file == "04_sweet_ffene.txt")
        return Script{
            WalkTo{tileX(13)},       // picks up the ffene on the way
            Hold{0.1f, false, 1},    // face the wall, so Umbra floats behind Kato
            WaitUntil{umbraSettled}, // Umbra catches up
            Feed{},
            WaitUntil{umbraLanded},
            JumpTo{0, 20, umbraX},        // onto the sleeping shadow
            JumpTo{tileX(14.5f), 20, {}}, // and up the wall
            WalkTo{tileX(26)},
        };
    if (file == "05_rolling_ledges.txt")
        return Script{
            RunJump{5 * T - 10, 1, 12, 6}, // onto the ledge
            WalkTo{tileX(9)},
            WaitUntil{platformAtLeft(0)},
            Hold{1, false, 20},
            WaitUntil{platformAtRight(0)},
            Hold{1, false, 16},
            WalkTo{tileX(22)},
            WaitUntil{platformAtLeft(1)},
            Hold{1, false, 10},
            WaitUntil{platformAtRight(1)},
            WalkTo{tileX(39)},
        };
    if (file == "06_heavy_heart.txt")
        return Script{
            WalkTo{tileX(9.6f), 3.0f},
            Hold{0.1f, false, 1}, // face right, so Umbra floats over the plate
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded},
            WaitUntil{gateFullyOpen},
            WalkTo{tileX(32)},
        };
    if (file == "07_friends_nearby.txt")
        return Script{
            WalkTo{tileX(8.6f)},                 // passes Mukisa on the way
            Paint{{10 * T, 12 * T - 24, T, 24}}, // a slab on the plate
            Jump{1, 14, 10},                     // hop over our own slab
            RunJump{16 * T - 30, 1, 14, 4},
            RunJump{24 * T - 30, 1, 14, 4},
            RunJump{30 * T - 40, 1, 20, 6},
            WalkTo{tileX(42)},
        };
    if (file == "08_night_burrow.txt")
        return Script{
            WalkTo{tileX(15)},
            Paint{{16 * T, 12 * T, 8 * T, 24}}, // a glowing bridge in the dark
            WalkTo{tileX(32)},
            Hold{0.1f, false, 1}, // face the wall
            WaitUntil{umbraSettled},
            Feed{},
            WaitUntil{umbraLanded},
            JumpTo{0, 20, umbraX},
            JumpTo{tileX(33.5f), 20, {}},
            WalkTo{tileX(44)},
        };
    return std::nullopt;
}

} // namespace lumbra::script
