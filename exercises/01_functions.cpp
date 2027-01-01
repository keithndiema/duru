// Exercise 1 — functions, references and const.
// Real code: World::paintCost and World::tryPaint in src/game/World.cpp
//
// `const Rect& r` means: borrow the rectangle, do not copy it, do not change it.
#include "check.hpp"

struct Rect {
    float x, y, w, h;
};

// TODO 1: a block costs 1 ink for every 48 x 48 pixels of area.
float paintCost(const Rect& r) {
    (void)r; // delete this line: it only silences a warning
    return 0.0f;
}

// TODO 2: if there is enough ink, take the cost away from `ink` and return
// true. If not, leave `ink` alone and return false. Why is `ink` a reference?
bool spendInk(float& ink, const Rect& r) {
    (void)ink;
    (void)r;
    return false;
}

int main() {
    check(paintCost({0, 0, 48, 48}) == 1.0f, "one tile costs 1 ink");
    check(paintCost({5, 9, 96, 24}) == 1.0f, "a long thin block costs by area too");
    float ink = 1.5f;
    check(spendInk(ink, {0, 0, 48, 48}) && ink == 0.5f, "painting uses up ink");
    check(!spendInk(ink, {0, 0, 48, 48}) && ink == 0.5f, "too little ink changes nothing");
    return finish();
}
