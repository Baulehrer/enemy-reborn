// The packed formats: films and saved games, also damaged ones.
#include "app/files.hpp"
#include "app/film.hpp"
#include "app/pack.hpp"
#include "app/saves.hpp"
#include "check.hpp"

#include <random>

using namespace enemy;

namespace {

void checkFilm(const std::filesystem::path& file, int pictures) {
    auto film = FilmReader::open(file);
    CHECK(film.has_value());
    if (!film) {
        return;
    }
    CHECK(film->width() == 360 && film->height() == 200 && film->rate() == 50 && film->pictures() == pictures);
    int count = 0;
    while (film->next()) {
        ++count;
    }
    CHECK(count == pictures);
}

}  // namespace

int main(int, char** argv) {
    const std::filesystem::path intro = argv[1];
    TemporaryFolder folder;
    std::mt19937 random(1);

    Bytes data(300000);
    for (std::size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<std::uint8_t>(i % 1000 < 900 ? i / 1000 : random());
    }
    const Bytes fast = packFast(data);
    const Bytes tight = packSmall(data);
    CHECK(fast.size() < data.size() / 2 && tight.size() < data.size() / 2);
    CHECK(unpackFast(fast, data.size()) == data);
    CHECK(unpackSmall(tight, data.size()) == data);
    CHECK(unpackFast(fast, data.size() + 1).empty());
    CHECK(unpackSmall(tight, data.size() + 1).empty());
    CHECK(unpackFast(std::span(fast).first(fast.size() / 2), data.size()).empty());
    CHECK(unpackSmall(std::span(tight).first(tight.size() / 2), data.size()).empty());

    // More colours over time than a palette holds.
    std::vector<std::vector<std::uint32_t>> pictures;
    for (int i = 0; i < 700; ++i) {
        std::vector<std::uint32_t> picture(64 * 20);
        for (std::size_t p = 0; p < picture.size(); ++p) {
            picture[p] = p % 7 == 0 ? static_cast<std::uint32_t>((i / 3) * 65793 & 0xFFFFFF) : static_cast<std::uint32_t>((p / 40 + static_cast<std::size_t>(i / 50)) * 4097);
        }
        pictures.push_back(picture);
    }
    {
        FilmWriter writer(folder.path / "test.film", 64, 20, 50);
        for (const auto& picture : pictures) {
            writer.add(picture);
        }
        CHECK(writer.finish());
    }
    auto film = FilmReader::open(folder.path / "test.film");
    CHECK(film.has_value() && film->pictures() == 700);
    for (std::size_t i = 0; film && i < pictures.size(); ++i) {
        const bool there = film->next();
        const bool same = there && std::equal(pictures[i].begin(), pictures[i].end(), film->pixels().begin(), [](std::uint32_t a, std::uint32_t b) { return ((a ^ b) & 0xFFFFFF) == 0; });
        if (!same) {
            CHECK(same);
            break;
        }
    }
    CHECK(film && !film->next());
    Bytes half = readFile(folder.path / "test.film");
    half.resize(half.size() / 2);
    CHECK(writeFile(folder.path / "half.film", half));
    if (auto damaged = FilmReader::open(folder.path / "half.film")) {
        int count = 0;
        while (damaged->next() && count < 1000) {
            ++count;
        }
        CHECK(count < 700);
    }
    CHECK(!FilmReader::open(folder.path / "missing.film"));

    checkFilm(intro / "de.film", 19204);
    checkFilm(intro / "en.film", 19186);

    const SavedGame game{Game::enemy2, Tongue::english, 1700000000, data};
    CHECK(writeGame(folder.path / "one.state", game));
    const auto again = readGame(folder.path / "one.state");
    CHECK(again && again->game == game.game && again->tongue == game.tongue && again->when == game.when && again->state == data);
    Bytes saved = readFile(folder.path / "one.state");
    saved.resize(saved.size() - 100);
    CHECK(writeFile(folder.path / "short.state", saved));
    CHECK(!readGame(folder.path / "short.state"));
    CHECK(!readGame(folder.path / "missing.state"));
    CHECK(writeFile(folder.path / "wrong.state", data));
    CHECK(!readGame(folder.path / "wrong.state"));
    return failures == 0 ? 0 : 1;
}
