// =============================================================================
//  game/Autopilot.cpp — plays a level from a script, like a robot with a gamepad.
//
//  std::visit looks at which kind of action comes next, and runs the lambda written
//  for that kind. If you add an action and forget its lambda, it will not compile.
// =============================================================================
#include "game/Autopilot.hpp"

#include <algorithm>
#include <cmath>
#include <ostream>
#include <sstream>

namespace lumbra::script {

namespace {
/// "Overloaded" lambda set: the standard trick for std::visit with lambdas.
template <class... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>; // C++17 deduction guide
} // namespace

InputFrame Autopilot::next(const World& world) {
    InputFrame in;
    if (finished()) return in;
    const Player& p = world.player();
    const int f = frame_++;

    std::visit(Overloaded{
                   [&](const Hold& a) {
                       in.moveX = a.moveX;
                       in.jumpHeld = a.jump;
                       in.jumpPressed = a.jump && f == 0;
                       if (f + 1 >= a.frames) advance();
                   },
                   [&](const WalkTo& a) {
                       const float dx = a.x - p.body.box.center().x;
                       // Brake a little early: deceleration takes ~12 px.
                       if (std::fabs(dx) <= a.tolerance && std::fabs(p.body.vel.x) < 40.0f) {
                           advance();
                       } else if (std::fabs(dx) > a.tolerance + 10.0f) {
                           in.moveX = dx > 0 ? 1.0f : -1.0f;
                       } else {
                           in.moveX = dx > 0 ? 0.25f : -0.25f;
                       }
                       if (f > 60 * 20) {
                           timedOut_ = true;
                           advance();
                       }
                   },
                   [&](const Jump& a) {
                       in.moveX = a.moveX;
                       in.jumpPressed = f == 0;
                       in.jumpHeld = f < a.holdFrames;
                       if (f + 1 >= a.holdFrames + a.afterFrames) advance();
                   },
                   [&](const RunJump& a) {
                       in.moveX = a.dir;
                       const float x = p.body.box.center().x;
                       const bool passed = a.dir > 0 ? x >= a.atX : x <= a.atX;
                       if (jumpFrame_ < 0) {
                           if (passed) {
                               jumpFrame_ = 0;
                               in.jumpPressed = true;
                               in.jumpHeld = true;
                           } else if (f > 60 * 20) {
                               timedOut_ = true;
                               advance();
                           }
                       } else {
                           ++jumpFrame_;
                           in.jumpHeld = jumpFrame_ < a.holdFrames;
                           if (jumpFrame_ + 1 >= a.holdFrames + a.afterFrames) advance();
                       }
                   },
                   [&](const JumpTo& a) {
                       const float goal = a.dynamicX ? a.dynamicX(world) : a.x;
                       const float dx = goal - p.body.box.center().x;
                       // Proportional steering: full speed when far, gentle when close.
                       in.moveX = std::fabs(dx) < 4.0f
                                      ? 0.0f
                                      : std::max(-1.0f, std::min(1.0f, dx / 40.0f));
                       // Take off only from the ground (a person waits to land first).
                       if (jumpFrame_ < 0) {
                           if (p.body.onGround) {
                               jumpFrame_ = 0;
                               in.jumpPressed = true;
                           }
                       } else {
                           ++jumpFrame_;
                       }
                       in.jumpHeld = jumpFrame_ >= 0 && jumpFrame_ < a.holdFrames;
                       if (jumpFrame_ > 5 && p.body.onGround)
                           advance();
                       else if (f > 240) {
                           timedOut_ = true;
                           advance();
                       }
                   },
                   [&](const WaitUntil& a) {
                       in.moveX = a.moveX;
                       if (a.condition && a.condition(world))
                           advance();
                       else if (f > a.timeoutFrames) {
                           timedOut_ = true;
                           advance();
                       }
                   },
                   [&](const Paint& a) {
                       in.paint = a.rect;
                       advance();
                   },
                   [&](const Feed&) {
                       in.feedPressed = true;
                       advance();
                   },
                   [&](const Wait& a) {
                       if (f + 1 >= a.frames) advance();
                   },
                   [&](const WaitGrounded& a) {
                       if (p.body.onGround && f > 0)
                           advance();
                       else if (f > a.timeoutFrames) {
                           timedOut_ = true;
                           advance();
                       }
                   },
                   [&](const WaitUmbraState& a) {
                       const auto& k = world.umbra();
                       if (k && k->state() == a.state)
                           advance();
                       else if (f > a.timeoutFrames) {
                           timedOut_ = true;
                           advance();
                       }
                   },
               },
               script_[index_]);
    return in;
}

RunResult run(const Level& level, const Script& script, int maxFrames, std::ostream* trace) {
    World world(level);
    Autopilot pilot(script);
    RunResult result;
    std::ostringstream log;
    for (int frame = 0; frame < maxFrames; ++frame) {
        const std::size_t before = pilot.actionIndex();
        const InputFrame in = pilot.next(world);
        world.step(in);
        for (const auto& e : world.events())
            if (e.type == EventType::PaintRejected)
                log << "[f" << frame << "] paint rejected at action " << before << "\n";
        result.frames = frame + 1;
        if (trace && frame % 15 == 0) {
            const auto& b = world.player().body;
            *trace << "f" << frame << " act" << pilot.actionIndex() << " kato(" << b.box.center().x
                   << "," << b.box.bottom() << ") vel(" << b.vel.x << "," << b.vel.y << ") ground"
                   << b.onGround << " kind" << static_cast<int>(b.groundKind);
            if (const auto& k = world.umbra())
                *trace << " umbra:" << stateName(k->state()) << "(" << k->center().x << ","
                       << k->center().y << ")";
            *trace << " plate" << world.platePressed() << " gate" << world.gateOpen() << "\n";
        }
        if (world.status() != WorldStatus::Playing) break;
    }
    // Give a Won/Dead world a moment so tests see the final status.
    result.status = world.status();
    result.scriptTimedOut = pilot.timedOut();
    const auto c = world.player().body.box.center();
    log << "end: status=" << static_cast<int>(result.status) << " frames=" << result.frames
        << " kato=(" << c.x << "," << c.y << ") action=" << pilot.actionIndex()
        << " ink=" << world.inkLeft();
    result.log = log.str();
    return result;
}

} // namespace lumbra::script
