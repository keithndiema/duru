// Exercise 6 — virtual functions and std::unique_ptr: a stack of screens.
// Real code: src/app/Screen.hpp and App in src/app/App.cpp
#include "check.hpp"

#include <memory>
#include <string>
#include <vector>

class Screen {
public:
    virtual ~Screen() = default; // why does a base class need this?
    virtual std::string name() const = 0;
    virtual bool pausesBelow() const { return false; }
};

class PlayScreen : public Screen {
public:
    std::string name() const override { return "play"; }
};

// TODO 1: write PauseScreen. Its name is "pause", and it pauses what is below.

// TODO 2: push a PauseScreen onto the stack with std::make_unique.
void openPause(std::vector<std::unique_ptr<Screen>>& stack) {
    (void)stack;
}

// TODO 3: the name of the top screen, or "" when the stack is empty.
std::string topName(const std::vector<std::unique_ptr<Screen>>& stack) {
    (void)stack;
    return "?";
}

int main() {
    std::vector<std::unique_ptr<Screen>> stack;
    check(topName(stack).empty(), "an empty stack has no top screen");
    stack.push_back(std::make_unique<PlayScreen>());
    check(topName(stack) == "play", "the level is on top");
    openPause(stack);
    check(stack.size() == 2 && topName(stack) == "pause", "pause opens over it");
    check(stack.back()->pausesBelow(), "and the level below stops");
    stack.pop_back(); // the unique_ptr deletes the screen: no `delete` needed
    check(topName(stack) == "play", "closing it returns to the level");
    return finish();
}
