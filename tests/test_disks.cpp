// Recognising, importing and preparing disks.
#include "app/files.hpp"
#include "app/library.hpp"
#include "check.hpp"

#include <map>

using namespace enemy;
using Result = ImportNote::Result;

int main(int, char** argv) {
    const std::filesystem::path included = argv[1];
    TemporaryFolder folder;

    std::map<std::string, Bytes> disks;
    for (const DiskKind& kind : kDisks) {
        Bytes disk = readFile(included / fileName(kind));
        CHECK(disk.size() == kDiskSize);
        CHECK(looksLikeEnemy(disk));
        disks[fileName(kind)] = std::move(disk);
    }

    // The same side of the other language is close, everything else is far away.
    const auto like = [&](const char* a, const char* b) { return likeness(disks.at(a), disks.at(b)); };
    CHECK(like("enemy1-de-a.adf", "enemy1-de-a.adf") == 1.0);
    CHECK(like("enemy1-de-a.adf", "enemy1-en-a.adf") > 0.8);
    CHECK(like("enemy2-de-b.adf", "enemy2-en-b.adf") > 0.8);
    CHECK(like("enemy1-de-a.adf", "enemy2-de-a.adf") < 0.3);
    CHECK(like("enemy1-de-a.adf", "enemy1-de-b.adf") < 0.3);

    // The disks for the free Kickstart, byte by byte those of the releases before 1.0.
    const auto prepared = [&](const char* name, Game game) {
        Bytes disk = disks.at(name);
        const Changes changes = prepare(disk, game, Part::game);
        CHECK(changes.closesWorkbench && changes.allLevels && (changes.startsPart || game == Game::enemy2));
        return checksum(disk);
    };

    CHECK(prepared("enemy1-de-a.adf", Game::enemy1) == 0xBB89C3FE);
    CHECK(prepared("enemy1-en-a.adf", Game::enemy1) == 0x84F4DA8E);
    CHECK(prepared("enemy2-de-a.adf", Game::enemy2) == 0xE134A065);
    CHECK(prepared("enemy2-en-a.adf", Game::enemy2) == 0x58F3F6A2);

    Library library(included, folder.path / "root");
    const DiskKind first{Game::enemy1, Tongue::german, Side::a};
    CHECK(library.origin(first) == Library::Origin::included);
    CHECK(library.has(Game::enemy2, Tongue::english));
    CHECK(!library.hasOwn());
    const std::uint32_t before = library.mark(Game::enemy1, Tongue::german);

    // Somebody's own disk: some bytes of a file are different.
    Bytes own = disks.at("enemy1-de-a.adf");
    for (std::size_t i = 0; i < 40; ++i) {
        own[600 * 512 + 100 + i] ^= 0x55;
    }
    Bytes other(kDiskSize, 0xA5);
    const auto put = [&](const char* name, const Bytes& data) {
        CHECK(writeFile(folder.path / name, data));
        return folder.path / name;
    };
    const auto notes = library.import({put("same.adf", disks.at("enemy2-en-b.adf")), put("own.adf", own), put("other.adf", other), put("short.adf", Bytes(1000)), folder.path / "missing.adf"});
    CHECK(notes.size() == 5);
    CHECK(notes.at(0).result == Result::included);
    CHECK(notes.at(1).result == Result::added && notes.at(1).kind == first);
    CHECK(notes.at(2).result == Result::notEnemy);
    CHECK(notes.at(3).result == Result::notEnemy || notes.at(3).result == Result::unreadable);
    CHECK(notes.at(4).result == Result::unreadable);

    CHECK(library.origin(first) == Library::Origin::own);
    CHECK(library.hasOwn());
    CHECK(library.mark(Game::enemy1, Tongue::german) != before);
    const auto playable = library.prepare(Game::enemy1, Tongue::german);
    CHECK(playable && readFile(playable->a).size() == kDiskSize && readFile(playable->b) == disks.at("enemy1-de-b.adf"));
    CHECK(playable && readFile(playable->a) != own);
    library.preferOwn(false);
    CHECK(library.origin(first) == Library::Origin::included);
    CHECK(library.mark(Game::enemy1, Tongue::german) == before);
    CHECK(readFile(folder.path / "own.adf") == own);  // the player's file stays as it is

    // Without the included disks the own ones still count.
    Library alone(folder.path / "nothing", folder.path / "root");
    CHECK(alone.origin(first) == Library::Origin::own);
    CHECK(!alone.has(Game::enemy1, Tongue::german));
    CHECK(!alone.prepare(Game::enemy1, Tongue::german));
    return failures == 0 ? 0 : 1;
}
