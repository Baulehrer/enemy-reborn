#include "app/film.hpp"

#include "app/pack.hpp"

#include <algorithm>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

namespace enemy {
namespace {

constexpr std::string_view kMagic = "ENEMYFLM";
constexpr std::uint32_t kBlockPictures = 500;
constexpr std::uint32_t kLongest = 64U << 20U;  // unpacked; only damaged files want more
constexpr int kStaysMost = 255;
constexpr int kIndicesMost = 96;

void put(std::ostream& out, std::uint32_t value) {
    const char bytes[] = {static_cast<char>(value), static_cast<char>(value >> 8), static_cast<char>(value >> 16), static_cast<char>(value >> 24)};
    out.write(bytes, sizeof bytes);
}

std::uint32_t get(std::istream& in) {
    std::uint8_t bytes[4]{};
    in.read(reinterpret_cast<char*>(bytes), sizeof bytes);
    return bytes[0] | static_cast<std::uint32_t>(bytes[1]) << 8 | static_cast<std::uint32_t>(bytes[2]) << 16 | static_cast<std::uint32_t>(bytes[3]) << 24;
}

}  // namespace

std::optional<FilmReader> FilmReader::open(const std::filesystem::path& file) {
    FilmReader film;
    film.in_.open(file, std::ios::binary);
    std::string magic(kMagic.size(), '\0');
    film.in_.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    film.width_ = static_cast<int>(get(film.in_));
    film.height_ = static_cast<int>(get(film.in_));
    film.rate_ = static_cast<int>(get(film.in_));
    film.pictures_ = static_cast<int>(get(film.in_));
    film.blocks_ = get(film.in_);
    if (!film.in_ || magic != kMagic || film.width_ < 1 || film.width_ > 2000 || film.height_ < 1 || film.height_ > 2000 || film.rate_ < 1 || film.pictures_ < 1) {
        return std::nullopt;
    }
    film.pixels_.assign(static_cast<std::size_t>(film.width_) * static_cast<std::size_t>(film.height_), 0);
    return film;
}

bool FilmReader::readBlock() {
    if (blocks_ == 0) {
        return false;
    }
    --blocks_;
    (void)get(in_);  // pictures
    const std::uint32_t length = get(in_), packedLength = get(in_);
    if (!in_ || length > kLongest || packedLength > kLongest) {
        return false;
    }
    std::vector<std::uint8_t> packed(packedLength);
    in_.read(reinterpret_cast<char*>(packed.data()), static_cast<std::streamsize>(packed.size()));
    if (!in_) {
        return false;
    }
    block_ = unpackSmall(packed, length);
    if (block_.empty()) {
        return false;
    }
    at_ = 0;
    palette_.fill(0);
    indices_.assign(pixels_.size(), 0);
    return true;
}

bool FilmReader::next() {
    if (stays_ > 0) {
        --stays_;
        return true;
    }
    if (at_ >= block_.size() && !readBlock()) {
        return false;
    }
    if (block_.size() - at_ < 2) {
        return false;
    }
    stays_ = block_[at_] - 1;
    const std::size_t colours = block_[at_ + 1];
    at_ += 2;
    if (block_.size() - at_ < 4 * colours + indices_.size()) {
        return false;
    }
    for (std::size_t i = 0; i < colours; ++i, at_ += 4) {
        palette_[block_[at_]] = static_cast<std::uint32_t>(block_[at_ + 1]) << 16 | static_cast<std::uint32_t>(block_[at_ + 2]) << 8 | block_[at_ + 3];
    }
    for (std::size_t i = 0; i < indices_.size(); ++i, ++at_) {
        indices_[i] ^= block_[at_];
        pixels_[i] = palette_[indices_[i]];
    }
    return true;
}

FilmWriter::FilmWriter(const std::filesystem::path& file, int width, int height, int rate)
    : out_(file, std::ios::binary | std::ios::trunc), width_(width), height_(height), rate_(rate) {
    out_.write(kMagic.data(), static_cast<std::streamsize>(kMagic.size()));
    for (int i = 0; i < 5; ++i) {
        put(out_, 0);  // known at the end
    }
}

void FilmWriter::add(const std::vector<std::uint32_t>& picture) {
    ++pictures_;
    if (stays_ > 0 && stays_ < kStaysMost && picture == before_ && inBlock_ < kBlockPictures) {
        ++stays_;
        ++inBlock_;
        return;
    }
    endEntry();
    if (inBlock_ >= kBlockPictures) {
        endBlock();
    }
    if (inBlock_ == 0) {
        palette_.fill(0);
        indices_.assign(picture.size(), 0);
    }
    ++inBlock_;
    stays_ = 1;

    // Where only the colours changed, the pixels keep their indices: each index gets the colour that most of its
    // pixels have now. The others look for an index with their colour, or take a free one.
    std::array<std::unordered_map<std::uint32_t, int>, 256> now;
    for (std::size_t i = 0; i < picture.size(); ++i) {
        ++now[indices_[i]][picture[i] & 0xFFFFFFU];
    }
    std::array<std::uint32_t, 256> palette = palette_;
    std::array<bool, 256> used{};
    std::unordered_map<std::uint32_t, std::uint8_t> indexOf;
    for (std::size_t index = 0; index < 256; ++index) {
        if (now[index].empty()) {
            continue;
        }
        const auto most = std::max_element(now[index].begin(), now[index].end(), [](const auto& a, const auto& b) { return a.second < b.second; });
        palette[index] = most->first;
        used[index] = true;
        indexOf.try_emplace(most->first, static_cast<std::uint8_t>(index));
    }
    // Scenes that follow each other leave several indices for the same colour. From time to time they become one again.
    const bool tidy = std::count(used.begin(), used.end(), true) > kIndicesMost;
    if (tidy) {
        used.fill(false);
        for (const auto& [colour, index] : indexOf) {
            used[index] = true;
        }
    }
    std::vector<std::uint8_t> indices(picture.size());
    for (std::size_t i = 0; i < picture.size(); ++i) {
        const std::uint32_t colour = picture[i] & 0xFFFFFFU;
        if (!tidy && palette[indices_[i]] == colour) {
            indices[i] = indices_[i];
            continue;
        }
        const auto found = indexOf.find(colour);
        if (found != indexOf.end()) {
            indices[i] = found->second;
            continue;
        }
        const auto free = std::find(used.begin(), used.end(), false);
        if (free == used.end()) {
            throw std::runtime_error("A picture has more than 256 colours.");
        }
        const auto index = static_cast<std::uint8_t>(free - used.begin());
        used[index] = true;
        palette[index] = colour;
        indexOf[colour] = index;
        indices[i] = index;
    }
    entry_.assign(1, 0);
    for (std::size_t index = 0; index < 256; ++index) {
        if (palette[index] != palette_[index]) {
            ++entry_[0];
            entry_.insert(entry_.end(), {static_cast<std::uint8_t>(index), static_cast<std::uint8_t>(palette[index] >> 16),
                                         static_cast<std::uint8_t>(palette[index] >> 8), static_cast<std::uint8_t>(palette[index])});
        }
    }
    for (std::size_t i = 0; i < indices.size(); ++i) {
        entry_.push_back(indices[i] ^ indices_[i]);
    }
    palette_ = palette;
    indices_ = std::move(indices);
    before_ = picture;
}

void FilmWriter::endEntry() {
    if (stays_ > 0) {
        block_.push_back(static_cast<std::uint8_t>(stays_));
        block_.insert(block_.end(), entry_.begin(), entry_.end());
        stays_ = 0;
    }
}

void FilmWriter::endBlock() {
    const std::vector<std::uint8_t> packed = packSmall(block_);
    put(out_, inBlock_);
    put(out_, static_cast<std::uint32_t>(block_.size()));
    put(out_, static_cast<std::uint32_t>(packed.size()));
    out_.write(reinterpret_cast<const char*>(packed.data()), static_cast<std::streamsize>(packed.size()));
    ++blocks_;
    block_.clear();
    inBlock_ = 0;
}

bool FilmWriter::finish() {
    endEntry();
    if (!block_.empty()) {
        endBlock();
    }
    out_.seekp(static_cast<std::streamoff>(kMagic.size()));
    for (const std::uint32_t value : {static_cast<std::uint32_t>(width_), static_cast<std::uint32_t>(height_), static_cast<std::uint32_t>(rate_), pictures_, blocks_}) {
        put(out_, value);
    }
    out_.flush();
    return static_cast<bool>(out_);
}

}  // namespace enemy
