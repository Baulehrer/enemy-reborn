#include "app/audio.hpp"

#include "machine/machine.hpp"

#include <algorithm>
#include <array>

namespace enemy {
namespace {

constexpr int kFrame = 2 * sizeof(std::int16_t);
constexpr int kWanted = kSoundRate / 20;  // in the queue

}  // namespace

Audio::Audio() {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("No sound: %s", SDL_GetError());
        return;
    }
    const SDL_AudioSpec format{SDL_AUDIO_S16, 2, kSoundRate};
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, nullptr, nullptr);
    if (stream_ == nullptr) {
        SDL_Log("No sound: %s", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(stream_);
}

Audio::~Audio() { SDL_DestroyAudioStream(stream_); }

void Audio::volume(int percent) {
    if (stream_ != nullptr) {
        const float level = static_cast<float>(percent) / 100.0F;
        SDL_SetAudioStreamGain(stream_, level * level);
    }
}

void Audio::play(std::span<const std::int16_t> sound) {
    if (stream_ == nullptr) {
        return;
    }
    const int queued = SDL_GetAudioStreamQueued(stream_) / kFrame;
    if (queued > kSoundRate / 5) {
        return;
    }
    if (queued == 0) {
        // Silence to start with, or after an interruption.
        static constexpr std::array<std::int16_t, 2 * kWanted> silence{};
        SDL_PutAudioStreamData(stream_, silence.data(), static_cast<int>(sizeof silence));
    }
    // The clocks of the picture and of the sound never agree exactly. Up to half a percent is not audible.
    const float drift = static_cast<float>(queued - kWanted) / static_cast<float>(kWanted);
    SDL_SetAudioStreamFrequencyRatio(stream_, 1.0F + 0.005F * std::clamp(drift, -1.0F, 1.0F));
    SDL_PutAudioStreamData(stream_, sound.data(), static_cast<int>(sound.size_bytes()));
}

void Audio::pause(bool paused) {
    if (stream_ == nullptr) {
        return;
    }
    if (paused) {
        SDL_PauseAudioStreamDevice(stream_);
    } else {
        SDL_ResumeAudioStreamDevice(stream_);
    }
}

void Audio::clear() {
    if (stream_ != nullptr) {
        SDL_ClearAudioStream(stream_);
    }
}

}  // namespace enemy
