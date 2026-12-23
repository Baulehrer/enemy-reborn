// test_machine DISKS GAME LANGUAGE LEVELS LEVEL...: starts a game with the free Kickstart, chooses levels, saves and loads.
#include "app/library.hpp"
#include "check.hpp"

#include <algorithm>
#include <cstdlib>
#include <set>

using namespace enemy;

namespace {

constexpr int kLeft = 20, kTop = 42, kWidth = 320, kHeight = 200, kBar = 163;

std::vector<std::uint32_t> area(const Picture& picture, int x, int y, int width, int height) {
    std::vector<std::uint32_t> result;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            result.push_back(picture.pixels[static_cast<std::ptrdiff_t>(kTop + y + row) * picture.stride + kLeft + x + column] & 0xFFFFFF);
        }
    }
    return result;
}

}  // namespace

int main(int argc, char** argv) {
    const Game game = std::string(argv[2]) == "2" ? Game::enemy2 : Game::enemy1;
    const Tongue tongue = std::string(argv[3]) == "en" ? Tongue::english : Tongue::german;
    TemporaryFolder folder;
    const Library library(argv[1], folder.path);
    const auto disks = library.prepare(game, tongue);
    CHECK(disks.has_value());
    if (!disks) {
        return 1;
    }

    Machine machine(folder.path / "amiga");
    CHECK(!machine.running());
    CHECK(machine.start(*disks));
    const auto run = [&](int pictures) {
        for (int i = 0; i < pictures; ++i) {
            machine.run();
        }
    };
    const auto push = [&](const Joystick& joystick, int rest) {
        machine.joystick(0, joystick);
        run(4);
        machine.joystick(0, {});
        run(rest);
    };
    run(game == Game::enemy1 ? 1700 : 2500);
    CHECK(machine.running());
    CHECK(machine.picture().width >= kLeft + kWidth && machine.picture().height >= kTop + kHeight);
    CHECK(!machine.sound().empty());
    const Bytes title = machine.save();
    CHECK(!title.empty());

    // The field with the code of the level.
    const auto code = [&] { return area(machine.picture(), 194, 122, 74, 12); };
    const auto first = code();
    CHECK(std::set<std::uint32_t>(first.begin(), first.end()).size() > 1);

    // F1 and letters. What is typed is red, not green.
    machine.key(282, true);
    machine.key(282, false);
    run(40);
    for (unsigned letter : {'a', 'b', 'c'}) {
        machine.key(letter, true);
        machine.key(letter, false);
        run(5);
    }
    run(20);
    CHECK(code() != first);

    std::set<std::vector<std::uint32_t>> scenes;
    for (int i = 4; i < argc; ++i) {
        const int level = std::atoi(argv[i]);
        CHECK(machine.load(title));
        run(5);
        CHECK(code() == first);
        Joystick up;
        up.up = true;
        for (int step = 1; step < level; ++step) {
            push(up, 12);
        }
        run(20);
        CHECK(level == 1 || code() != first);
        Joystick fire;
        fire.fire = true;
        for (int step = 0; step < 12; ++step) {
            push(fire, 200);
        }
        run(300);
        // The grey bar below the scene only exists in a level.
        const auto bar = area(machine.picture(), 0, kBar, kWidth, kHeight - kBar);
        const auto grey = static_cast<std::size_t>(std::count_if(bar.begin(), bar.end(), [](std::uint32_t c) {
            const int r = static_cast<int>(c >> 16 & 255), g = static_cast<int>(c >> 8 & 255), b = static_cast<int>(c & 255);
            return r > 100 && r < 200 && std::abs(r - g) < 40 && std::abs(g - b) < 40;
        }));
        if (grey * 3 < bar.size()) {
            std::fprintf(stderr, "level %d: only %zu of %zu points are grey\n", level, grey, bar.size());
            ++failures;
        }
        scenes.insert(area(machine.picture(), 0, 0, kWidth, kBar - 3));
    }
    CHECK(scenes.size() == static_cast<std::size_t>(argc - 4));

    machine.stop();
    CHECK(!machine.running());
    CHECK(!machine.load(title));
    return failures == 0 ? 0 : 1;
}
