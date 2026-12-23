// The intro of Enemy as it leaves the Amiga: every picture in its own pixels and colours, nothing lost.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <vector>

namespace enemy {

// A file starts with the head: "ENEMYFLM", then as 32 bit numbers width, height, pictures a second, number of pictures
// and number of blocks. A block is the number of its pictures, its length unpacked and packed, and the packed data. Each
// entry is: how many pictures it stays, how many colours change, those as index, red, green, blue, and the
// differences (XOR) of the indices to the entry before. Every block starts from an empty picture.
class FilmReader {
public:
    [[nodiscard]] static std::optional<FilmReader> open(const std::filesystem::path& file);

    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }
    [[nodiscard]] int pictures() const { return pictures_; }
    [[nodiscard]] int rate() const { return rate_; }

    // The next picture. False at the end or if the file is damaged.
    [[nodiscard]] bool next();
    [[nodiscard]] const std::vector<std::uint32_t>& pixels() const { return pixels_; }

private:
    [[nodiscard]] bool readBlock();

    std::ifstream in_;
    int width_ = 0;
    int height_ = 0;
    int rate_ = 0;
    int pictures_ = 0;
    std::uint32_t blocks_ = 0;
    std::vector<std::uint8_t> block_;
    std::size_t at_ = 0;
    int stays_ = 0;
    std::array<std::uint32_t, 256> palette_{};
    std::vector<std::uint8_t> indices_;
    std::vector<std::uint32_t> pixels_;
};

class FilmWriter {
public:
    FilmWriter(const std::filesystem::path& file, int width, int height, int rate);
    void add(const std::vector<std::uint32_t>& picture);
    [[nodiscard]] bool finish();

private:
    void endEntry();
    void endBlock();

    std::ofstream out_;
    int width_;
    int height_;
    int rate_;
    std::uint32_t pictures_ = 0;
    std::uint32_t blocks_ = 0;
    std::uint32_t inBlock_ = 0;
    std::vector<std::uint8_t> block_;
    std::vector<std::uint8_t> entry_;  // without its first byte
    int stays_ = 0;
    std::vector<std::uint32_t> before_;
    std::array<std::uint32_t, 256> palette_{};
    std::vector<std::uint8_t> indices_;
};

}  // namespace enemy
