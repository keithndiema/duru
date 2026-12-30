#include "game/Physics.hpp"

namespace lumbra {

namespace {

enum class Axis { X, Y };

void moveAxis(Body& body, float d, Axis axis, const std::vector<Solid>& solids,
              MoveResult& result) {
    if (d == 0.0f) return;
    const Rect before = body.box;
    if (axis == Axis::X)
        body.box.x += d;
    else
        body.box.y += d;

    for (const Solid& s : solids) {
        if (before.overlaps(s.rect)) continue; // already inside: ignore (see header)
        if (!body.box.overlaps(s.rect)) continue;

        if (axis == Axis::X) {
            // Snap flush against the side we hit.
            body.box.x = d > 0 ? s.rect.left() - body.box.w : s.rect.right();
            body.vel.x = 0.0f;
            body.hitWall = true;
        } else if (d > 0) {
            body.box.y = s.rect.top() - body.box.h;
            if (!body.onGround) {
                result.landed = true;
                result.impactSpeed = body.vel.y;
            }
            body.onGround = true;
            body.groundKind = s.kind;
            body.groundIndex = s.index;
            body.vel.y = 0.0f;
        } else {
            body.box.y = s.rect.bottom();
            body.vel.y = 0.0f;
            body.hitCeiling = true;
        }
    }
}

} // namespace

MoveResult moveAndCollide(Body& body, Vec2 delta, const std::vector<Solid>& solids) {
    MoveResult result;
    body.hitWall = false;
    body.hitCeiling = false;
    const bool wasOnGround = body.onGround;
    moveAxis(body, delta.x, Axis::X, solids, result);

    // We only know we are grounded if the Y move pushes us back up this step.
    body.onGround = false;
    moveAxis(body, delta.y, Axis::Y, solids, result);
    if (wasOnGround && body.onGround) result.landed = false; // still walking, not a landing
    return result;
}

} // namespace lumbra
