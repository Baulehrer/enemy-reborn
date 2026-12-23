// Plays without a window: machine_probe FOLDER PICTURES OUT [frame:player:buttons]... | key:frame:code | save:frame | load:frame
#include "machine/machine.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

using namespace enemy;

static std::uint64_t sum(const Picture& p) {
    std::uint64_t h = 14695981039346656037ULL;
    for (int i = 0; i < p.width * p.height; ++i) h = (h ^ (p.pixels[i] & 0xFFFFFF)) * 1099511628211ULL;
    return h;
}

static void write(const Picture& p, const std::string& name) {
    std::FILE* f = std::fopen(name.c_str(), "wb");
    std::fprintf(f, "P6\n%d %d\n255\n", p.width, p.height);
    for (int i = 0; i < p.width * p.height; ++i) for (int s : {16, 8, 0}) std::fputc(p.pixels[i] >> s & 255, f);
    std::fclose(f);
}

int main(int argc, char** argv) {
    // FOLDER holds a.adf and b.adf; several folders with commas are played one after the other.
    std::string folders = argv[1];
    const int pictures = std::atoi(argv[2]);
    const std::string out = argv[3];
    const int every = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 250;
    Machine machine(out + "-core");
    int round = 0;
    for (std::size_t at = 0; at <= folders.size(); ++round) {
        const std::size_t end = std::min(folders.find(',', at), folders.size());
        const std::string folder = folders.substr(at, end - at);
        at = end + 1;
        if (!machine.start({folder + "/a.adf", folder + "/b.adf"})) return std::puts("start failed"), 1;
        const auto begin = std::chrono::steady_clock::now();
        Bytes state;
        std::uint64_t all = 0, tone = 0;
        int turns = 0;
        for (int i = 0; i < pictures; ++i) {
            for (int a = 4; a < argc; ++a) {
                int frame, player; char buttons[16] = "";
                unsigned code; int down;
                if (std::sscanf(argv[a], "key:%d:%u:%d", &frame, &code, &down) == 3) { if (frame == i) machine.key(code, down != 0); }
                else if (std::sscanf(argv[a], "save:%d", &frame) == 1) { if (frame == i) { state = machine.save(); std::printf("saved %zu at %d\n", state.size(), i); } }
                else if (std::sscanf(argv[a], "load:%d", &frame) == 1) { if (frame == i) std::printf("loaded %d at %d\n", machine.load(state), i); }
                else if (std::sscanf(argv[a], "%d:%d:%15s", &frame, &player, buttons) >= 2 && frame == i) {
                    Joystick j; j.up = std::strchr(buttons, 'u'); j.down = std::strchr(buttons, 'd'); j.left = std::strchr(buttons, 'l');
                    j.right = std::strchr(buttons, 'r'); j.fire = std::strchr(buttons, 'f');
                    machine.joystick(player, j);
                }
            }
            machine.run();
            all = all * 31 + sum(machine.picture());
            for (std::int16_t s : machine.sound()) tone = tone * 31 + static_cast<std::uint16_t>(s);
            const int where = machine.track(0) * 100 + machine.track(1);
            if (where != turns) { turns = where; if (std::getenv("DRIVE")) std::printf("tracks %d at %d\n", turns, i); }
            if (every > 0 && i % every == every - 1) {
                char name[64]; std::snprintf(name, sizeof name, "-%d-%05d.ppm", round, i + 1);
                write(machine.picture(), out + name);
            }
        }
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        std::printf("%s: %dx%d, %.0f pictures a second, last %016llx, all %016llx, sound %016llx\n", folder.c_str(), machine.picture().width, machine.picture().height,
                    pictures / s, (unsigned long long)sum(machine.picture()), (unsigned long long)all, (unsigned long long)tone);
        machine.stop();
    }
}
