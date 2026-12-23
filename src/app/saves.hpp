// Saved games: the whole Amiga, packed.
#pragma once

#include "machine/disk_image.hpp"

#include <reborn/settings.hpp>

#include <cstdint>
#include <filesystem>
#include <optional>

namespace enemy {

struct SavedGame {
    Game game = Game::enemy1;
    Tongue tongue = Tongue::german;
    std::int64_t when = 0;  // seconds since 1970
    Bytes state;
};

[[nodiscard]] std::optional<SavedGame> readGame(const std::filesystem::path& file);
[[nodiscard]] bool writeGame(const std::filesystem::path& file, const SavedGame& game);

[[nodiscard]] reborn::Text nameOf(Game game);
[[nodiscard]] reborn::Text timeOf(const SavedGame& game);  // day and time of the player's clock

}  // namespace enemy
