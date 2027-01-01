// Exercise 8 — templates: one function for many types.
// Real code: clampv in src/core/MathUtil.hpp, rl::Handle in src/platform/RaylibHandles.hpp
#include "check.hpp"

#include <string>
#include <vector>

// Without templates you would write this once for int, once for float...
int clampInt(int v, int low, int high) {
    return v < low ? low : (v > high ? high : v);
}

// TODO 1: make clampAny work for any type T, the way clampInt works for int.
template <typename T> T clampAny(T v, T low, T high) {
    (void)low;
    (void)high;
    return v;
}

// TODO 2: does the vector contain `wanted`? It must work for any type that
// can be compared with ==.
template <typename T> bool contains(const std::vector<T>& items, const T& wanted) {
    (void)items;
    (void)wanted;
    return false;
}

int main() {
    check(clampInt(9, 0, 5) == 5, "the int version is done for you");
    check(clampAny(9, 0, 5) == 5 && clampAny(-2, 0, 5) == 0, "clamping ints");
    check(clampAny(0.25f, 0.5f, 1.0f) == 0.5f, "the same code clamps floats");
    check(contains(std::vector<int>{1, 2, 3}, 2), "finding a number");
    check(contains<std::string>({"brush", "block"}, "block"), "finding a word");
    check(!contains<std::string>({"brush", "block"}, "umbra"), "and not finding one");
    return finish();
}
