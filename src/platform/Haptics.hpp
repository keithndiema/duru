// =============================================================================
//  platform/Haptics.hpp — phone vibration, optional and fail-safe.
//
//  On Android this calls the Java Vibrator service through JNI (the Java
//  Native Interface, the bridge between C++ and Java). Everywhere else it
//  does nothing. If anything at all goes wrong (no vibrator, missing
//  permission, a JNI exception), haptics quietly switch themselves off. The
//  game must never crash because a phone cannot buzz.
// =============================================================================
#pragma once

namespace lumbra::haptics {

void init();
void shutdown();
/// Short buzz. `ms` is clamped to 5..100 so no event can buzz annoyingly.
void pulse(int ms);
[[nodiscard]] bool available();

} // namespace lumbra::haptics
