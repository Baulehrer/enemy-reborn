// The Amiga 1200 on which Enemy runs: the UAE core, two disk drives, two joysticks and a keyboard. No window.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace enemy {

inline constexpr int kSoundRate = 44100;
inline constexpr double kPicturesPerSecond = 50.0;

using Bytes = std::vector<std::uint8_t>;

struct Joystick {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool fire = false;
};

// What the monitor gets, 0x??RRGGBB in low resolution.
struct Picture {
    const std::uint32_t* pixels = nullptr;
    int width = 0;
    int height = 0;
    int stride = 0;  // pixels from line to line
};

struct Disks {
    std::filesystem::path a;
    std::filesystem::path b;
};

// The core keeps everything in global variables, so there can be only one.
class Machine {
public:
    // The core may write small files into the folder. With a folder of original Kickstarts it uses the one for the
    // Amiga 1200 there, otherwise the free AROS that is part of the core.
    explicit Machine(std::filesystem::path folder, std::filesystem::path kickstarts = {});
    ~Machine();
    Machine(const Machine&) = delete;
    Machine& operator=(const Machine&) = delete;

    // Switches the Amiga on. Both disks must lie in the same folder, which becomes the working folder of the program;
    // they are never written to.
    [[nodiscard]] bool start(const Disks& disks);
    void stop();
    [[nodiscard]] bool running() const;

    void run();  // until the next picture
    [[nodiscard]] const Picture& picture() const;
    [[nodiscard]] std::span<const std::int16_t> sound() const;  // of this picture: left, right, left ...
    [[nodiscard]] int track(int drive) const;  // where the head of the drive is

    void joystick(int player, const Joystick& joystick);  // 0 or 1
    void key(unsigned code, bool down);                   // see keys.hpp
    void stereo(int percent);                             // 100: as the Amiga

    [[nodiscard]] Bytes save() const;  // empty on failure
    [[nodiscard]] bool load(std::span<const std::uint8_t> state);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace enemy
