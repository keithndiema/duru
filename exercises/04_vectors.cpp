// Exercise 4 — std::vector, loops and lambdas.
// Real code: Umbra::nearestHuntable and World::step
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

struct Block {
    float x;
    float eaten; // 0 = whole, 1 = gone
};

// TODO 1: return a pointer to the block nearest to `umbraX`, or nullptr when
// there are none. Why must the loop use `Block&` and not `Block`?
Block* nearest(std::vector<Block>& blocks, float umbraX) {
    (void)blocks;
    (void)umbraX;
    return nullptr;
}

// TODO 2: remove every block that is fully eaten. Look up std::remove_if, and
// give it a lambda: [](const Block& b) { return ...; }
void removeEaten(std::vector<Block>& blocks) {
    (void)blocks;
}

int main() {
    std::vector<Block> none;
    check(nearest(none, 0) == nullptr, "no blocks, no target");
    std::vector<Block> blocks{{10, 0}, {50, 1}, {90, 0.5f}, {200, 1}};
    Block* b = nearest(blocks, 60);
    check(b != nullptr && b->x == 50, "the nearest block is found");
    check(b == &blocks[1], "...and it is the real one, not a copy");
    removeEaten(blocks);
    check(blocks.size() == 2, "eaten blocks are gone");
    check(blocks.size() == 2 && blocks[0].x == 10 && blocks[1].x == 90,
          "the others keep their order");
    return finish();
}
