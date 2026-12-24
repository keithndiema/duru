// =============================================================================
//  core/Synth.hpp — tiny software synthesiser for Alba's sounds and music.
//
//  Every sound in the game is MADE here from maths: no audio files at all.
//
//  * Karplus–Strong plucked string (Karplus & Strong, 1983): fill a short
//    delay line with noise, then repeatedly average neighbouring samples.
//    The averaging is a low-pass filter, so the noise "rings down" into a
//    warm plucked tone whose pitch is sampleRate / delayLength. It is the
//    heart of our adungu-like (Ugandan bow-harp) music.
//  * A balafon voice (West African wooden xylophone): sines for the bar,
//    buzzing noise for the gourd resonator. Used for the colony's sounds.
//  * Sweeps, noise bursts and envelopes for the sound effects.
//
//  Output is mono float samples in [-1, 1]; the platform layer converts them
//  to 16-bit PCM for raylib.
// =============================================================================
#pragma once

#include <cstdint>
#include <vector>

namespace alba::synth {

inline constexpr int kSampleRate = 22050;

using Buffer = std::vector<float>;

/// What sound effect to build. `enum class` keeps the names scoped.
enum class Effect {
    Jump,
    Land,
    Step,
    Paint,
    PaintFail,
    Chomp,
    Gulp,
    Fruit,
    Sleep,
    Wake,
    Hug,
    Hurt,
    Shrink,
    Plate,
    Click,
    Back,
    Star,
    Tuber, ///< picked up food (balafon)
    Share, ///< gave food to the colony (balafon run)
    Greet, ///< a colony member says hello
    Full,  ///< Kizikiza is full
    Shove, ///< Kizikiza drags a block
    Count, ///< number of effects (not a real effect)
};

/// Build one sound effect.
Buffer makeEffect(Effect e);

/// Build the looping background tune (~35 s). Notes that ring past the end
/// wrap around to the start, so the loop point is seamless.
Buffer makeMusicLoop();

/// One Karplus–Strong pluck added into `out` starting at sample `start`
/// (wrapping around if `wrap` is true).
void addPluck(Buffer& out, std::size_t start, float freq, float amp, float seconds,
              float brightness, std::uint32_t seed, bool wrap);

/// Scale to a peak of `peak` and gently soft-clip.
void normalize(Buffer& b, float peak);

/// Convert to 16-bit signed PCM.
std::vector<std::int16_t> toPcm16(const Buffer& b);

} // namespace alba::synth
