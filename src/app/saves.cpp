#include "app/saves.hpp"

#include "app/files.hpp"
#include "app/pack.hpp"

#include <SDL3/SDL_time.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cstdio>
#include <string_view>

namespace enemy {
namespace {

// The number changes when the core can no longer read older states. After it: game, language, time, length of the state,
// checksum of the packed state, all little endian, and the packed state.
constexpr std::string_view kMark = "Enemy Reborn 1\n";
constexpr std::size_t kHead = kMark.size() + 2 + 8 + 4 + 4;
constexpr std::uint32_t kLongest = 64U << 20U;

void put(Bytes& data, std::uint64_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) {
        data.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    }
}

std::uint64_t get(const Bytes& data, std::size_t at, int bytes) {
    std::uint64_t value = 0;
    for (int i = bytes - 1; i >= 0; --i) {
        value = value << 8 | data[at + static_cast<std::size_t>(i)];
    }
    return value;
}

}  // namespace

std::optional<SavedGame> readGame(const std::filesystem::path& file) {
    const Bytes data = readFile(file);
    if (data.size() < kHead || !std::equal(kMark.begin(), kMark.end(), data.begin()) || data[kMark.size()] > 1 || data[kMark.size() + 1] > 1) {
        return std::nullopt;
    }
    SavedGame game;
    game.game = data[kMark.size()] == 0 ? Game::enemy1 : Game::enemy2;
    game.tongue = data[kMark.size() + 1] == 0 ? Tongue::german : Tongue::english;
    game.when = static_cast<std::int64_t>(get(data, kMark.size() + 2, 8));
    const auto length = static_cast<std::uint32_t>(get(data, kMark.size() + 10, 4)), sum = static_cast<std::uint32_t>(get(data, kMark.size() + 14, 4));
    const std::span packed = std::span(data).subspan(kHead);
    if (length > kLongest || checksum(packed) != sum) {
        return std::nullopt;
    }
    game.state = unpackFast(packed, length);
    return game.state.empty() ? std::nullopt : std::optional(std::move(game));
}

bool writeGame(const std::filesystem::path& file, const SavedGame& game) {
    const std::vector<std::uint8_t> packed = packFast(game.state);
    Bytes data(kMark.begin(), kMark.end());
    data.push_back(game.game == Game::enemy1 ? 0 : 1);
    data.push_back(game.tongue == Tongue::german ? 0 : 1);
    put(data, static_cast<std::uint64_t>(game.when), 8);
    put(data, game.state.size(), 4);
    put(data, checksum(packed), 4);
    data.insert(data.end(), packed.begin(), packed.end());
    return writeFile(file, data);
}

reborn::Text nameOf(Game game) { return game == Game::enemy1 ? "Enemy 1" : "Enemy 2"; }

reborn::Text timeOf(const SavedGame& game) {
    SDL_DateTime time{};
    if (!SDL_TimeToDateTime(SDL_SECONDS_TO_NS(game.when), &time, true)) {
        return {};
    }
    char english[64], german[64];
    std::snprintf(english, sizeof english, "%04d-%02d-%02d, %d:%02d", time.year, time.month, time.day, time.hour, time.minute);
    std::snprintf(german, sizeof german, "%d.%d.%04d, %d:%02d Uhr", time.day, time.month, time.year, time.hour, time.minute);
    return {english, german};
}

}  // namespace enemy
