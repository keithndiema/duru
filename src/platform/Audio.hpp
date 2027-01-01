// =============================================================================
//  platform/Audio.hpp — plays the synthesised sounds and streams the music.
//
//  Sounds are generated once at start-up (core/Synth) and uploaded to raylib.
//  The music is one ~31 s loop held in memory and fed to an AudioStream a
//  small chunk at a time, so it loops with no gap.
//
//  C++ concept: std::array of RAII handles. When Audio is destroyed, every
//  Sound and the stream are released automatically, in reverse order of
//  construction, and the audio device (a member too) closes last of all.
// =============================================================================
#pragma once

#include "core/Synth.hpp"
#include "platform/RaylibHandles.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace lumbra {

using Sfx = synth::Effect;

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    /// Build every sound and the music (~0.3 s of CPU). Safe to call once.
    void generate();
    [[nodiscard]] bool generated() const { return generated_; }

    void play(Sfx s, float volume = 1.0f, float pitch = 1.0f);
    /// Keep the music stream fed. Call every frame.
    void update(float dt);

    void setSoundEnabled(bool on) { soundOn_ = on; }
    void setMusicEnabled(bool on) { musicOn_ = on; }
    void setSfxVolume(float v) { sfxVolume_ = v; }
    void setMusicVolume(float v) { musicVolume_ = v; }
    /// 0..1 extra attenuation of the music (e.g. 0.4 while paused).
    void setMusicDuck(float d) { duckTarget_ = d; }

private:
    static constexpr int kVoices = 3; ///< overlapping copies per effect (aliases)
    static constexpr int kStreamChunk = 2048;

    rl::AudioDevice device_; // declared first: constructed first, destroyed last
    std::array<std::array<Sound, kVoices>, static_cast<std::size_t>(Sfx::Count)> voices_{};
    std::array<rl::SoundHandle, static_cast<std::size_t>(Sfx::Count)> sounds_{};
    std::array<int, static_cast<std::size_t>(Sfx::Count)> nextVoice_{};
    std::vector<std::int16_t> music_;
    std::size_t musicPos_ = 0;
    rl::AudioStreamHandle stream_;
    std::vector<std::int16_t> chunk_;
    bool generated_ = false;
    bool soundOn_ = true;
    bool musicOn_ = true;
    float sfxVolume_ = 0.8f;
    float musicVolume_ = 0.6f;
    float duck_ = 1.0f;
    float duckTarget_ = 1.0f;
    float fade_ = 0.0f; ///< music fades in after start-up
};

} // namespace lumbra
