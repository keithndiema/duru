// =============================================================================
//  core/Synth.cpp — every sound in the game, worked out as numbers.
//
//  A sound is a long list of numbers, 22,050 of them for each second: the position of
//  the loudspeaker over time. The plucked strings use Karplus-Strong: a burst of
//  noise goes round a short loop and is averaged a little each time, like a real
//  string losing its brightness.
// =============================================================================
#include "core/Synth.hpp"

#include "core/MathUtil.hpp"
#include "core/Rng.hpp"

#include <algorithm>
#include <cmath>

namespace lumbra::synth {

namespace {

constexpr float kSr = static_cast<float>(kSampleRate);

std::size_t samples(float seconds) {
    return static_cast<std::size_t>(seconds * kSr);
}

/// Exponential decay envelope with a tiny attack to avoid clicks.
float env(float t, float attack, float decay) {
    const float a = attack > 0 ? clampv(t / attack, 0.0f, 1.0f) : 1.0f;
    return a * std::exp(-t / decay);
}

/// Sine sweep from f0 to f1 (exponential glide sounds natural to the ear).
Buffer sweep(float seconds, float f0, float f1, float attack, float decay, float squareMix = 0.0f) {
    Buffer b(samples(seconds));
    float phase = 0.0f;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kSr;
        const float u = t / seconds;
        const float f = f0 * std::pow(f1 / f0, u);
        phase += kTau * f / kSr;
        const float s = std::sin(phase);
        const float sq = s >= 0 ? 1.0f : -1.0f;
        b[i] = ((1.0f - squareMix) * s + squareMix * sq * 0.6f) * env(t, attack, decay);
    }
    return b;
}

/// Filtered noise burst. `cutoff` 0..1: higher = brighter.
Buffer noise(float seconds, float cutoff, float attack, float decay, std::uint32_t seed) {
    Buffer b(samples(seconds));
    Rng rng(seed);
    float lp = 0.0f;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kSr;
        lp += cutoff * (rng.range(-1.0f, 1.0f) - lp);
        b[i] = lp * env(t, attack, decay);
    }
    return b;
}

void mixInto(Buffer& dst, const Buffer& src, std::size_t at, float gain) {
    if (dst.size() < at + src.size()) dst.resize(at + src.size(), 0.0f);
    for (std::size_t i = 0; i < src.size(); ++i)
        dst[at + i] += src[i] * gain;
}

// D major pentatonic (D E F# A B): an open, harp-friendly scale.
float note(int degree, int octave) {
    static constexpr float kPenta[5] = {293.66f, 329.63f, 369.99f, 440.00f, 493.88f}; // D4..B4
    while (degree < 0) {
        degree += 5;
        --octave;
    }
    octave += degree / 5;
    return kPenta[degree % 5] * std::pow(2.0f, static_cast<float>(octave));
}

/// A balafon note: the West African wooden xylophone. A struck wooden bar
/// rings at its fundamental plus a strong partial near 4x (bars are carved to
/// tune it there), decays fast, and the gourd resonator under each bar has a
/// thin membrane that adds a soft BUZZ. We make all three with sines and a
/// little filtered noise, gated by the same envelope.
Buffer balafon(float freq, float seconds, std::uint32_t seed) {
    Buffer b(samples(seconds));
    std::uint32_t r = seed * 2654435761u + 1u;
    float lp = 0.0f;
    for (std::size_t i = 0; i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float e = env(t, 0.002f, seconds * 0.35f);
        const float bar = std::sin(kTau * freq * t) +
                          0.35f * std::sin(kTau * freq * 3.98f * t) * std::exp(-t * 18.0f);
        r = r * 1664525u + 1013904223u; // tiny LCG: deterministic noise
        const float n = static_cast<float>(r >> 9) / 4194304.0f - 1.0f;
        lp += (n - lp) * 0.08f; // low-passed noise = the gourd's buzz
        const float buzz = lp * (0.5f + 0.5f * std::sin(kTau * freq * t)) * 0.6f;
        b[i] = (bar + buzz) * e;
    }
    return b;
}

} // namespace

void addPluck(Buffer& out, std::size_t start, float freq, float amp, float seconds,
              float brightness, std::uint32_t seed, bool wrap) {
    const auto period = static_cast<std::size_t>(std::max(2.0f, kSr / freq));
    std::vector<float> line(period);
    Rng rng(seed);
    // Seed the string with slightly smoothed noise (a softer finger pluck).
    float prev = 0.0f;
    for (auto& v : line) {
        const float n = rng.range(-1.0f, 1.0f);
        prev = prev + brightness * (n - prev);
        v = prev;
    }
    const std::size_t n = samples(seconds);
    const float fadeStart = static_cast<float>(n) * 0.8f;
    std::size_t idx = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t next = (idx + 1) % period;
        const float s = line[idx];
        // The averaging filter + slight loss = the string's decay.
        line[idx] = 0.996f * 0.5f * (line[idx] + line[next]);
        idx = next;
        float fade = 1.0f;
        if (static_cast<float>(i) > fadeStart)
            fade = 1.0f - (static_cast<float>(i) - fadeStart) / (static_cast<float>(n) - fadeStart);
        std::size_t pos = start + i;
        if (pos >= out.size()) {
            if (!wrap) break;
            pos %= out.size();
        }
        out[pos] += s * amp * fade;
    }
}

void normalize(Buffer& b, float peak) {
    float maxAbs = 1e-6f;
    for (float v : b)
        maxAbs = std::max(maxAbs, std::fabs(v));
    const float g = peak / maxAbs;
    for (float& v : b)
        v = std::tanh(v * g * 1.1f) / std::tanh(1.1f);
}

std::vector<std::int16_t> toPcm16(const Buffer& b) {
    std::vector<std::int16_t> out(b.size());
    std::transform(b.begin(), b.end(), out.begin(), [](float v) {
        return static_cast<std::int16_t>(clampv(v, -1.0f, 1.0f) * 32000.0f);
    });
    return out;
}

Buffer makeEffect(Effect e) {
    Buffer b;
    switch (e) {
    case Effect::Jump:
        b = sweep(0.16f, 320.0f, 720.0f, 0.004f, 0.08f, 0.25f);
        break;
    case Effect::Land:
        b = noise(0.14f, 0.08f, 0.002f, 0.04f, 7);
        mixInto(b, sweep(0.12f, 120.0f, 60.0f, 0.002f, 0.05f), 0, 0.8f);
        break;
    case Effect::Step:
        b = noise(0.05f, 0.15f, 0.001f, 0.012f, 11);
        break;
    case Effect::Paint: {
        b = noise(0.32f, 0.25f, 0.03f, 0.12f, 3); // brush swoosh
        addPluck(b, samples(0.05f), note(2, 1), 0.7f, 0.35f, 0.6f, 5, false);
        addPluck(b, samples(0.11f), note(4, 1), 0.5f, 0.3f, 0.6f, 6, false);
        break;
    }
    case Effect::PaintFail:
        b = sweep(0.09f, 180.0f, 150.0f, 0.002f, 0.05f, 0.7f);
        mixInto(b, sweep(0.09f, 150.0f, 120.0f, 0.002f, 0.05f, 0.7f), samples(0.11f), 1.0f);
        break;
    case Effect::Chomp:
        b = noise(0.12f, 0.5f, 0.001f, 0.025f, 17);
        mixInto(b, noise(0.08f, 0.35f, 0.001f, 0.02f, 18), samples(0.05f), 0.8f);
        break;
    case Effect::Gulp:
        b = sweep(0.28f, 260.0f, 70.0f, 0.01f, 0.1f);
        break;
    case Effect::Fruit:
        b.assign(samples(0.6f), 0.0f);
        addPluck(b, 0, note(0, 1), 0.6f, 0.5f, 0.7f, 21, false);
        addPluck(b, samples(0.07f), note(2, 1), 0.6f, 0.5f, 0.7f, 22, false);
        addPluck(b, samples(0.14f), note(4, 1), 0.7f, 0.45f, 0.7f, 23, false);
        break;
    case Effect::Sleep:
        b = sweep(0.9f, 520.0f, 180.0f, 0.06f, 0.35f);
        mixInto(b, sweep(0.9f, 390.0f, 135.0f, 0.06f, 0.35f), 0, 0.5f);
        break;
    case Effect::Wake:
        b = sweep(0.45f, 160.0f, 420.0f, 0.03f, 0.2f, 0.2f);
        break;
    case Effect::Hug: {
        b.assign(samples(1.8f), 0.0f);
        const int chord[] = {0, 2, 3, 5, 7};
        for (int i = 0; i < 5; ++i)
            addPluck(b, samples(0.06f * static_cast<float>(i)), note(chord[i], 0), 0.6f, 1.6f, 0.5f,
                     static_cast<std::uint32_t>(30 + i), false);
        break;
    }
    case Effect::Hurt:
        b = sweep(0.45f, 420.0f, 90.0f, 0.003f, 0.18f, 0.5f);
        mixInto(b, noise(0.2f, 0.3f, 0.001f, 0.06f, 41), 0, 0.5f);
        break;
    case Effect::Shrink:
        b.assign(samples(0.7f), 0.0f);
        for (int i = 0; i < 6; ++i)
            addPluck(b, samples(0.05f * static_cast<float>(i)), note(5 - i, 2), 0.45f, 0.4f, 0.8f,
                     static_cast<std::uint32_t>(50 + i), false);
        break;
    case Effect::Plate:
        b = noise(0.18f, 0.12f, 0.002f, 0.05f, 61);
        mixInto(b, sweep(0.18f, 90.0f, 70.0f, 0.002f, 0.08f, 0.3f), 0, 0.7f);
        break;
    case Effect::Click:
        b.assign(samples(0.2f), 0.0f);
        addPluck(b, 0, note(3, 1), 0.8f, 0.18f, 0.8f, 71, false);
        break;
    case Effect::Back:
        b.assign(samples(0.2f), 0.0f);
        addPluck(b, 0, note(0, 0), 0.8f, 0.18f, 0.7f, 72, false);
        break;
    case Effect::Star:
        b.assign(samples(0.5f), 0.0f);
        addPluck(b, 0, note(4, 1), 0.8f, 0.45f, 0.9f, 81, false);
        addPluck(b, samples(0.04f), note(2, 2), 0.5f, 0.45f, 0.9f, 82, false);
        break;
    case Effect::Tuber: // a found tuber: two bright balafon taps
        mixInto(b, balafon(note(4, 1), 0.35f, 91), 0, 0.8f);
        mixInto(b, balafon(note(2, 2), 0.4f, 92), samples(0.08f), 0.7f);
        break;
    case Effect::Share: { // giving food: a rising balafon run, warm and open
        const int run[] = {0, 2, 3, 4, 7};
        for (int i = 0; i < 5; ++i)
            mixInto(b, balafon(note(run[i], 1), 0.5f, static_cast<std::uint32_t>(100 + i)),
                    samples(0.07f * static_cast<float>(i)), 0.7f);
        break;
    }
    case Effect::Greet: // "hello!": a low two-note call, like a greeting hum
        mixInto(b, balafon(note(1, 0), 0.3f, 111), 0, 0.6f);
        mixInto(b, balafon(note(3, 0), 0.35f, 112), samples(0.12f), 0.6f);
        break;
    case Effect::Full: // the shadow, full: a slow, satisfied burp
        b = sweep(0.5f, 140.0f, 70.0f, 0.04f, 0.25f, 0.3f);
        mixInto(b, noise(0.4f, 0.05f, 0.03f, 0.2f, 121), 0, 0.5f);
        break;
    case Effect::Shove: // paint scraping along the soil
        b = noise(0.22f, 0.06f, 0.02f, 0.08f, 131);
        mixInto(b, sweep(0.2f, 95.0f, 80.0f, 0.01f, 0.08f, 0.6f), 0, 0.4f);
        break;
    case Effect::Count:
        break;
    }
    if (b.empty()) b.assign(samples(0.05f), 0.0f);
    normalize(b, 0.85f);
    return b;
}

Buffer makeMusicLoop() {
    // 12/8 lilt, ~79 BPM dotted-quarter: one pulse = 0.19 s, 12 pulses per bar.
    constexpr float kPulse = 0.19f; // unhurried: Lumbra's story is a gentle one
    constexpr int kBars = 16;
    constexpr int kPulsesPerBar = 12;
    const std::size_t total = samples(kPulse * kPulsesPerBar * kBars);
    Buffer out(total, 0.0f);
    const auto at = [&](int bar, int pulse) {
        return samples(kPulse * static_cast<float>(bar * kPulsesPerBar + pulse));
    };

    // Melody: scale degrees per pulse (-99 = rest). Four phrases, each 2 bars.
    // Interlocking, repetitive figures are typical of East African harp music.
    constexpr int R = -99;
    static constexpr int kPhrases[4][24] = {
        {4, R, 3, 2, R, 3, 4, R, 5, 4, R, 3, 2, R, 0, 2, R, 3, 2, R, 0, -1, R, R},
        {4, R, 3, 2, R, 3, 4, R, 5, 7, R, 5, 4, R, 3, 2, R, 0, 2, R, 3, 2, R, R},
        {5, R, 7, 5, R, 4, 3, R, 4, 5, R, 4, 3, R, 2, 0, R, 2, 3, R, 4, 2, R, R},
        {7, R, 5, 4, R, 5, 4, R, 3, 2, R, 3, 2, R, 0, -1, R, 0, 2, R, 0, 0, R, R},
    };
    static constexpr int kOrder[8] = {0, 1, 0, 2, 0, 1, 3, 2};
    // Bass roots per bar (scale degrees, two octaves down).
    static constexpr int kBass[16] = {0, 0, 3, 0, 0, 0, 3, 3, 3, 3, 0, 0, 3, 0, 0, 0};

    std::uint32_t seed = 1000;
    for (int bar = 0; bar < kBars; ++bar) {
        // Bass: dotted quarters on pulses 0 and 6 (the "heartbeat").
        addPluck(out, at(bar, 0), note(kBass[bar], -2), 0.55f, 1.6f, 0.35f, seed++, true);
        addPluck(out, at(bar, 6), note(kBass[bar] + 2, -2), 0.4f, 1.4f, 0.35f, seed++, true);
        // Mid ostinato: the harp's lower strings, interlocking with the melody.
        for (int p = 0; p < kPulsesPerBar; p += 3) {
            const int deg = kBass[bar] + ((p / 3) % 2 == 0 ? 2 : 4);
            addPluck(out, at(bar, p + 1), note(deg, -1), 0.28f, 0.9f, 0.45f, seed++, true);
        }
        // Melody (silent in the first 2 bars as an intro).
        if (bar >= 2) {
            const int phrase = kOrder[(bar / 2) % 8];
            for (int p = 0; p < kPulsesPerBar; ++p) {
                const int deg = kPhrases[phrase][(bar % 2) * kPulsesPerBar + p];
                if (deg == R) continue;
                addPluck(out, at(bar, p), note(deg, 0), 0.5f, 1.1f, 0.6f, seed++, true);
            }
        }
        // Soft shaker on the 12/8 accent pattern.
        static constexpr bool kShake[12] = {true, false, true, true, false, true,
                                            true, false, true, true, false, true};
        for (int p = 0; p < kPulsesPerBar; ++p) {
            if (!kShake[p]) continue;
            const Buffer s = noise(0.06f, 0.9f, 0.004f, 0.012f, seed++);
            const std::size_t start = at(bar, p);
            for (std::size_t i = 0; i < s.size(); ++i)
                out[(start + i) % total] += s[i] * (p % 6 == 0 ? 0.06f : 0.03f);
        }
    }
    // A very quiet drone (D + A) like a resonating gourd, with a slow swell.
    // Frequencies are nudged to a whole number of cycles per loop, so the
    // waveform joins up perfectly at the loop point (no click).
    const float loopSeconds = static_cast<float>(total) / kSr;
    const float fD = std::round(73.42f * loopSeconds) / loopSeconds;
    const float fA = std::round(110.0f * loopSeconds) / loopSeconds;
    for (std::size_t i = 0; i < total; ++i) {
        const float t = static_cast<float>(i) / kSr;
        const float swell = 0.5f + 0.5f * std::sin(kTau * t / (static_cast<float>(total) / kSr));
        out[i] += 0.035f * swell * (std::sin(kTau * fD * t) + 0.6f * std::sin(kTau * fA * t));
    }
    normalize(out, 0.7f);
    return out;
}

} // namespace lumbra::synth
