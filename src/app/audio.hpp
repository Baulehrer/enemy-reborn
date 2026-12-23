// Sound of the Amiga to the loudspeakers of the player.
#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <span>

namespace enemy {

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void volume(int percent);
    void play(std::span<const std::int16_t> sound);  // of one picture: left, right, left ...
    void pause(bool paused);
    void clear();

private:
    SDL_AudioStream* stream_ = nullptr;
};

}  // namespace enemy
