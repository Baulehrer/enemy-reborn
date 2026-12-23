// All disks: those that come with the program and those of the player.
#pragma once

#include "machine/disk_image.hpp"

#include <filesystem>
#include <optional>
#include <vector>

namespace enemy {

struct ImportNote {
    enum class Result { included, added, unknown, notEnemy, unreadable };
    std::filesystem::path source;
    Result result = Result::unreadable;
    DiskKind kind;
};

class Library {
public:
    // Disks of the player are copied to root/own, those ready to play are made in root/disks.
    Library(std::filesystem::path included, std::filesystem::path root);

    enum class Origin { none, included, own };
    [[nodiscard]] Origin origin(const DiskKind& kind) const;  // which one is played
    [[nodiscard]] bool has(Game game, Tongue tongue) const;   // both disks
    [[nodiscard]] bool hasOwn() const;
    void preferOwn(bool wanted) { preferOwn_ = wanted; }
    [[nodiscard]] bool prefersOwn() const { return preferOwn_; }

    [[nodiscard]] std::vector<ImportNote> import(const std::vector<std::filesystem::path>& files);
    // Copies with the changes for AROS. Nothing on failure.
    [[nodiscard]] std::optional<Disks> prepare(Game game, Tongue tongue) const;
    // Changes with the disks.
    [[nodiscard]] std::uint32_t mark(Game game, Tongue tongue) const;

private:
    [[nodiscard]] std::filesystem::path fileOf(const DiskKind& kind) const;
    [[nodiscard]] ImportNote importOne(const std::filesystem::path& file);

    std::filesystem::path included_;
    std::filesystem::path root_;
    bool preferOwn_ = true;
};

}  // namespace enemy
