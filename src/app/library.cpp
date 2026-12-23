#include "app/library.hpp"

#include "app/files.hpp"

#include <algorithm>
#include <array>
#include <system_error>
#include <utility>

namespace enemy {
namespace {

constexpr double kAlike = 0.5;  // the disks of the other game have less than a sixth in common
constexpr std::uintmax_t kLongest = 4U << 20U;

// Version 2.0 of both games, in the order of kDisks.
constexpr std::array<std::uint32_t, kDisks.size()> kKnown = {0xC35ED56EU, 0xD195DF2CU, 0xFC23CC1EU, 0xCE6E4037U,
                                                                0x39333C05U, 0x8D75BEDAU, 0x80F46AC2U, 0xAE33E9CEU};

bool isFile(const std::filesystem::path& file) {
    std::error_code error;
    return std::filesystem::is_regular_file(file, error);
}

std::vector<std::filesystem::path> withoutFolders(const std::vector<std::filesystem::path>& paths) {
    std::vector<std::filesystem::path> files;
    for (const auto& path : paths) {
        std::error_code error;
        if (!std::filesystem::is_directory(path, error)) {
            files.push_back(path);
            continue;
        }
        for (std::filesystem::directory_iterator at(path, error), end; !error && at != end; at.increment(error)) {
            std::string ending = at->path().extension().string();
            std::transform(ending.begin(), ending.end(), ending.begin(), [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
            if (ending == ".adf") {
                files.push_back(at->path());
            }
        }
    }
    return files;
}

}  // namespace

Library::Library(std::filesystem::path included, std::filesystem::path root) : included_(std::move(included)), root_(std::move(root)) {}

std::filesystem::path Library::fileOf(const DiskKind& kind) const {
    const std::filesystem::path own = root_ / "own" / fileName(kind), included = included_ / fileName(kind);
    return isFile(own) && (preferOwn_ || !isFile(included)) ? own : included;
}

Library::Origin Library::origin(const DiskKind& kind) const {
    const std::filesystem::path file = fileOf(kind);
    return !isFile(file) ? Origin::none : file.parent_path() == included_ ? Origin::included : Origin::own;
}

bool Library::has(Game game, Tongue tongue) const {
    return origin({game, tongue, Side::a}) != Origin::none && origin({game, tongue, Side::b}) != Origin::none;
}

bool Library::hasOwn() const {
    return std::any_of(kDisks.begin(), kDisks.end(), [&](const DiskKind& kind) { return isFile(root_ / "own" / fileName(kind)); });
}

ImportNote Library::importOne(const std::filesystem::path& file) {
    ImportNote note;
    note.source = file;
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(file, error);
    if (error || size > kLongest) {
        note.result = error ? ImportNote::Result::unreadable : ImportNote::Result::notEnemy;
        return note;
    }
    const Bytes disk = readFile(file);
    if (disk.size() != size) {
        return note;
    }
    if (!looksLikeEnemy(disk)) {
        note.result = ImportNote::Result::notEnemy;
        return note;
    }
    const std::uint32_t sum = checksum(disk);
    double best = 0;
    bool same = false;
    for (std::size_t i = 0; i < kDisks.size(); ++i) {
        const std::filesystem::path known = included_ / fileName(kDisks[i]);
        const double alike = sum == kKnown[i] ? 1.0 : isFile(known) ? likeness(disk, readFile(known)) : 0.0;
        if (alike > best) {
            best = alike;
            note.kind = kDisks[i];
            same = sum == kKnown[i] && isFile(known);
        }
    }
    if (best < kAlike) {
        note.result = ImportNote::Result::unknown;
    } else if (same) {
        note.result = ImportNote::Result::included;
    } else {
        note.result = writeFile(root_ / "own" / fileName(note.kind), disk) ? ImportNote::Result::added : ImportNote::Result::unreadable;
    }
    return note;
}

std::vector<ImportNote> Library::import(const std::vector<std::filesystem::path>& files) {
    std::vector<ImportNote> notes;
    for (const auto& file : withoutFolders(files)) {
        notes.push_back(importOne(file));
        preferOwn_ = preferOwn_ || notes.back().result == ImportNote::Result::added;
    }
    return notes;
}

std::uint32_t Library::mark(Game game, Tongue tongue) const {
    Bytes both = readFile(fileOf({game, tongue, Side::a}));
    const Bytes second = readFile(fileOf({game, tongue, Side::b}));
    both.insert(both.end(), second.begin(), second.end());
    return checksum(both);
}

std::optional<Disks> Library::prepare(Game game, Tongue tongue) const {
    Bytes first = readFile(fileOf({game, tongue, Side::a}));
    const Bytes second = readFile(fileOf({game, tongue, Side::b}));
    if (first.empty() || second.empty()) {
        return std::nullopt;
    }
    (void)enemy::prepare(first, game, Part::game);
    const std::string name = fileName({game, tongue, Side::a});
    const std::filesystem::path folder = root_ / "disks" / name.substr(0, name.rfind('-'));
    Disks disks{folder / "a.adf", folder / "b.adf"};
    if (!writeFile(disks.a, first) || !writeFile(disks.b, second)) {
        return std::nullopt;
    }
    return disks;
}

}  // namespace enemy
