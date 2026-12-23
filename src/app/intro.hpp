// The intro of Enemy with its sound.
#pragma once

#include "app/film.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <vector>

struct stb_vorbis;

namespace enemy {

class Intro {
public:
    // FILE.film and FILE.ogg. The sound may be missing.
    explicit Intro(const std::filesystem::path& file);
    ~Intro();
    Intro(const Intro&) = delete;
    Intro& operator=(const Intro&) = delete;

    [[nodiscard]] bool next();  // false at the end
    [[nodiscard]] const FilmReader& film() const { return *film_; }
    [[nodiscard]] std::span<const std::int16_t> sound(int stereo);  // of this picture, 100: as the Amiga

private:
    std::optional<FilmReader> film_;
    std::vector<std::uint8_t> packedSound_;
    stb_vorbis* reader_ = nullptr;
    std::vector<std::int16_t> sound_;
};

}  // namespace enemy
