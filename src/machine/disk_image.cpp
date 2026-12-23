#include "machine/disk_image.hpp"

#include <algorithm>
#include <string_view>
#include <vector>

namespace enemy {
namespace {

constexpr std::size_t kBlock = 512;
constexpr std::size_t kRoot = 880 * kBlock;
constexpr std::size_t kChecksum = 20;  // of a block with data

using Pattern = std::string_view;

std::uint32_t word(std::span<const std::uint8_t> data, std::size_t at) {
    return static_cast<std::uint32_t>(data[at]) << 24 | static_cast<std::uint32_t>(data[at + 1]) << 16 |
           static_cast<std::uint32_t>(data[at + 2]) << 8 | data[at + 3];
}

// The words of a block have to add up to zero.
void repair(Bytes& disk, std::size_t at) {
    const std::size_t block = at / kBlock * kBlock;
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < kBlock; i += 4) {
        sum += i == kChecksum ? 0 : word(disk, block + i);
    }
    sum = 0U - sum;
    for (std::size_t i = 0; i < 4; ++i) {
        disk[block + kChecksum + i] = static_cast<std::uint8_t>(sum >> (24 - 8 * i));
    }
}

std::vector<std::size_t> find(const Bytes& disk, Pattern wanted) {
    const Pattern all(reinterpret_cast<const char*>(disk.data()), disk.size());
    std::vector<std::size_t> found;
    for (std::size_t at = all.find(wanted); at != Pattern::npos; at = all.find(wanted, at + 1)) {
        found.push_back(at);
    }
    return found;
}

// Replaces the bytes at an offset from every place where the original stands.
bool replace(Bytes& disk, Pattern original, std::size_t offset, Pattern replacement) {
    const std::vector<std::size_t> places = find(disk, original);
    for (const std::size_t place : places) {
        std::copy(replacement.begin(), replacement.end(), disk.begin() + static_cast<std::ptrdiff_t>(place + offset));
        repair(disk, place + offset);
    }
    return !places.empty();
}

template <std::size_t N>
constexpr Pattern bytes(const char (&text)[N]) {
    return {text, N - 1};  // with zeros inside
}

}  // namespace

std::string fileName(const DiskKind& kind) {
    return std::string(kind.game == Game::enemy1 ? "enemy1" : "enemy2") + (kind.tongue == Tongue::german ? "-de" : "-en") +
           (kind.side == Side::a ? "-a" : "-b") + ".adf";
}

bool looksLikeEnemy(std::span<const std::uint8_t> disk) {
    if (disk.size() != kDiskSize || disk[0] != 'D' || disk[1] != 'O' || disk[2] != 'S') {
        return false;
    }
    const std::size_t name = kRoot + kBlock - 80;
    const Pattern title(reinterpret_cast<const char*>(disk.data() + name + 1), std::min<std::size_t>(disk[name], 30));
    return title.starts_with("ENEMY");
}

double likeness(std::span<const std::uint8_t> disk, std::span<const std::uint8_t> known) {
    if (disk.size() != known.size()) {
        return 0.0;
    }
    int used = 0, same = 0;
    for (std::size_t at = 0; at + kBlock <= known.size(); at += kBlock) {
        const auto block = known.subspan(at, kBlock);
        if (std::all_of(block.begin(), block.end(), [&](std::uint8_t byte) { return byte == block[0]; })) {
            continue;  // empty blocks are the same on all disks
        }
        ++used;
        same += std::equal(block.begin(), block.end(), disk.begin() + static_cast<std::ptrdiff_t>(at)) ? 1 : 0;
    }
    return used == 0 ? 0.0 : static_cast<double>(same) / used;
}

Changes prepare(Bytes& disk, Game game, Part part) {
    Changes changes;
    // "closewb" asks Intuition to close the Workbench. AROS never answers this one, so the call is left out.
    constexpr Pattern kCloses = bytes("\x4e\x55\x00\x00\x42\xa7\x48\x6c\x80\x02\x4e\xba\x06\xe2\x29\x40\x80\x1e\x20\x6c\x80\x1e\x4a\xa8\x00\x34"
                                      "\x50\x4f\x67\x0e\x20\x6c\x80\x1e\x2f\x28\x00\x34\x4e\xba\x07\x18\x58\x4f\x4e\xba\x07\x1e");
    changes.closesWorkbench = replace(disk, kCloses, 0x26, bytes("\x4e\x71\x4e\x71"));

    if (game == Game::enemy1) {
        // The disk starts the intro and then the game. Here only one of them, filled up with spaces.
        constexpr Pattern kBoth = "ENEMY_A:enif/enintro  >nil:\nENEMY_A:c/closewb\nENEMY_A:ef/enemy >nil:\n";
        std::string only = part == Part::game ? "ENEMY_A:c/closewb\nENEMY_A:ef/enemy >nil:\n" : "ENEMY_A:enif/enintro\nendcli\n";
        only.resize(kBoth.size(), ' ');
        changes.startsPart = replace(disk, kBoth, 0, only);
    }

    // The title starts at level 1 instead of the last one, and no longer asks for the codes of the levels before.
    const bool first = replace(disk, bytes("\x08\x40\x00\x00\x33\xc0\x00\x00"), 0, bytes("\x70\x01\x4e\x71"));
    const bool all = replace(disk, bytes("\x67\x00\x00\x0a\x13\xfc\x00\x22"), 0,
                             game == Game::enemy1 ? bytes("\x4e\x71\x4e\x71\x13\xfc\x00\x22") : bytes("\x4e\x71\x4e\x71\x13\xfc\x00\x1d"));
    changes.allLevels = first && all;
    return changes;
}

}  // namespace enemy
