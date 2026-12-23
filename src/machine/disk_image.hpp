// The disks of both games: which one an image is, and the few changes the free Kickstart needs.
#pragma once

#include "machine/machine.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace enemy {

inline constexpr std::size_t kDiskSize = 80 * 2 * 11 * 512;

enum class Game { enemy1, enemy2 };
enum class Tongue { german, english };
enum class Side { a, b };

struct DiskKind {
    Game game = Game::enemy1;
    Tongue tongue = Tongue::german;
    Side side = Side::a;

    [[nodiscard]] bool operator==(const DiskKind&) const = default;
};
inline constexpr std::array<DiskKind, 8> kDisks = {{
    {Game::enemy1, Tongue::german, Side::a},  {Game::enemy1, Tongue::german, Side::b},
    {Game::enemy1, Tongue::english, Side::a}, {Game::enemy1, Tongue::english, Side::b},
    {Game::enemy2, Tongue::german, Side::a},  {Game::enemy2, Tongue::german, Side::b},
    {Game::enemy2, Tongue::english, Side::a}, {Game::enemy2, Tongue::english, Side::b},
}};
[[nodiscard]] std::string fileName(const DiskKind& kind);  // "enemy1-de-a.adf"

// An image of a disk with the file system of the Amiga that is called ENEMY_A or ENEMY_B.
[[nodiscard]] bool looksLikeEnemy(std::span<const std::uint8_t> disk);
// Which part of the used blocks is the same on both disks: 0 to 1.
[[nodiscard]] double likeness(std::span<const std::uint8_t> disk, std::span<const std::uint8_t> known);

enum class Part { game, intro };

struct Changes {
    bool startsPart = false;       // the start file of the disk now starts only this part
    bool closesWorkbench = false;  // the small program "closewb" no longer waits forever under AROS
    bool allLevels = false;        // every level can be chosen without its code
};

// Changes the first disk in memory. Each change is made only where the original is found exactly.
Changes prepare(Bytes& disk, Game game, Part part);

}  // namespace enemy
