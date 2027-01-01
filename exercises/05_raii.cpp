// Exercise 5 — RAII: the destructor tidies up, whatever happens.
// Real code: rl::Handle in src/platform/RaylibHandles.hpp
//
// load() and unload() stand in for LoadTexture and UnloadTexture.
#include "check.hpp"

#include <utility>

int loaded = 0; // how many textures are on the graphics card right now
int load() {
    ++loaded;
    return 42;
}
void unload(int) {
    --loaded;
}

class Texture {
public:
    Texture() : id_(load()) {}
    // TODO 1: write the destructor. It must unload(id_), but only if id_ is not 0.

    // Copying is forbidden: two owners would unload the same texture twice.
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // TODO 2: moving hands the texture over. The new owner takes `other.id_`,
    // and the old one must be left with 0. std::exchange does both at once.
    Texture(Texture&& other) noexcept : id_(other.id_) {}

    int id() const { return id_; }

private:
    int id_ = 0;
};

int main() {
    {
        Texture t;
        check(loaded == 1, "the constructor loads");
    }
    check(loaded == 0, "leaving the scope unloads");
    loaded = 0;
    {
        Texture a;
        Texture b = std::move(a);
        check(b.id() == 42 && a.id() == 0, "moving hands the texture over");
    }
    check(loaded == 0, "...and it is unloaded exactly once");
    return finish();
}
