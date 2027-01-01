// =============================================================================
//  platform/Audio.cpp — plays the sounds that core/Synth.cpp worked out.
//
//  Each sound has a few "voices", so that two quick footsteps can overlap instead
//  of cutting each other off.
// =============================================================================
#include "platform/Audio.hpp"

#include "core/MathUtil.hpp"

#include <algorithm>

namespace lumbra {

Audio::Audio() = default;

Audio::~Audio() {
    // Aliases share their sample data with the parent sound; unload them first.
    for (auto& set : voices_)
        for (int v = 1; v < kVoices; ++v)
            if (set[static_cast<std::size_t>(v)].frameCount > 0)
                UnloadSoundAlias(set[static_cast<std::size_t>(v)]);
}

void Audio::generate() {
    if (generated_ || !device_.ready()) return;
    for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
        const auto idx = static_cast<std::size_t>(i);
        const auto pcm = synth::toPcm16(synth::makeEffect(static_cast<Sfx>(i)));
        // A Wave that simply *points at* our vector; LoadSoundFromWave copies
        // the samples, so the vector may be freed afterwards.
        Wave wave{};
        wave.frameCount = static_cast<unsigned int>(pcm.size());
        wave.sampleRate = synth::kSampleRate;
        wave.sampleSize = 16;
        wave.channels = 1;
        wave.data = const_cast<std::int16_t*>(pcm.data());
        sounds_[idx] = rl::SoundHandle(LoadSoundFromWave(wave));
        voices_[idx][0] = sounds_[idx].get();
        for (int v = 1; v < kVoices; ++v)
            voices_[idx][static_cast<std::size_t>(v)] = LoadSoundAlias(sounds_[idx].get());
    }

    music_ = synth::toPcm16(synth::makeMusicLoop());
    chunk_.resize(kStreamChunk);
    SetAudioStreamBufferSizeDefault(kStreamChunk);
    stream_ = rl::AudioStreamHandle(LoadAudioStream(synth::kSampleRate, 16, 1));
    PlayAudioStream(stream_.get());
    generated_ = true;
}

void Audio::play(Sfx s, float volume, float pitch) {
    if (!generated_ || !soundOn_) return;
    const auto idx = static_cast<std::size_t>(s);
    int& next = nextVoice_[idx];
    Sound& snd = voices_[idx][static_cast<std::size_t>(next)];
    next = (next + 1) % kVoices;
    SetSoundVolume(snd, clampv(volume * sfxVolume_, 0.0f, 1.0f));
    SetSoundPitch(snd, pitch);
    PlaySound(snd);
}

void Audio::update(float dt) {
    if (!generated_) return;
    fade_ = std::min(1.0f, fade_ + dt * 0.5f);
    duck_ = approach(duck_, duckTarget_, dt * 2.0f);
    const float vol = musicOn_ ? musicVolume_ * duck_ * fade_ : 0.0f;
    SetAudioStreamVolume(stream_.get(), vol);

    // Refill every buffer the device has finished playing.
    while (IsAudioStreamProcessed(stream_.get())) {
        for (auto& s : chunk_) {
            s = music_[musicPos_];
            musicPos_ = (musicPos_ + 1) % music_.size();
        }
        UpdateAudioStream(stream_.get(), chunk_.data(), kStreamChunk);
    }
}

} // namespace lumbra
