// exercises/check.hpp — a tiny test helper: prints each check, counts failures.
#pragma once
#include <iostream>

inline int failures = 0;

inline void check(bool ok, const char* what) {
    std::cout << (ok ? "  ok    " : "  TODO  ") << what << '\n';
    if (!ok) ++failures;
}
inline int finish() {
    std::cout << (failures == 0 ? "\nAll done. Next one!\n" : "\nNot yet. Keep going.\n");
    return failures == 0 ? 0 : 1;
}
