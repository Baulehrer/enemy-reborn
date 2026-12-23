// Records the intro of Enemy: record_intro DISK_A DISK_B FOLDER_WITH_KICKSTART OUT
//
// The intro does not run correctly under AROS. Whoever owns an original Kickstart 3.1 for the Amiga 1200 can record it
// with this program; the Kickstart (kick40068.A1200 in the folder) does not become part of the film. Writes OUT.film
// and OUT.wav; the sound is then packed with "ffmpeg -i OUT.wav -c:a libvorbis -q:a 5 OUT.ogg".
#include "app/film.hpp"
#include "machine/disk_image.hpp"
#include "machine/machine.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace enemy;

namespace {

constexpr int kTop = 42;  // the intro shows 200 lines, the rest of the television stays black
constexpr int kLines = 200;
constexpr int kMost = 30000;  // pictures; the intro needs about 19200

Bytes read(const std::string& file) {
    std::ifstream in(file, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(in), {});
}

bool write(const std::string& file, const Bytes& data) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(out);
}

// Neither the screen of the Workbench nor that of the start.
bool belongsToIntro(const Picture& picture) {
    for (int y = 0; y < picture.height; ++y) {
        if (y >= kTop && y < kTop + kLines) {
            continue;
        }
        const std::uint32_t* line = picture.pixels + static_cast<std::ptrdiff_t>(y) * picture.stride;
        if (std::any_of(line, line + picture.width, [](std::uint32_t colour) { return (colour & 0xFFFFFFU) != 0; })) {
            return false;
        }
    }
    return true;
}

void writeWav(const std::string& file, const std::vector<std::int16_t>& sound) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    const auto put = [&](std::uint32_t value, int bytes) { for (int i = 0; i < bytes; ++i) out.put(static_cast<char>(value >> (8 * i))); };
    const auto length = static_cast<std::uint32_t>(sound.size() * 2);
    out << "RIFF"; put(36 + length, 4); out << "WAVEfmt "; put(16, 4); put(1, 2); put(2, 2); put(kSoundRate, 4); put(kSoundRate * 4, 4); put(4, 2); put(16, 2);
    out << "data"; put(length, 4);
    for (const std::int16_t value : sound) put(static_cast<std::uint16_t>(value), 2);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 5) {
        std::puts("Usage: record_intro DISK_A DISK_B FOLDER_WITH_KICKSTART OUT");
        return 2;
    }
    const std::string out = argv[4];
    const std::filesystem::path work = out + "-work";
    std::filesystem::create_directories(work);
    Bytes a = read(argv[1]);
    if (!prepare(a, Game::enemy1, Part::intro).startsPart || !write((work / "a.adf").string(), a) || !write((work / "b.adf").string(), read(argv[2]))) {
        std::puts("These are not the disks of Enemy 1.");
        return 1;
    }
    Machine machine(work, argv[3]);
    if (!machine.start({work / "a.adf", work / "b.adf"})) {
        std::puts("The Amiga did not start.");
        return 1;
    }
    // The first picture of the intro follows on the last one of the start. The screen is black before it as well.
    FilmWriter* film = nullptr;
    std::vector<std::int16_t> sound;
    int pictures = 0;
    std::vector<std::uint32_t> part(static_cast<std::size_t>(machine.picture().width) * kLines);
    for (int i = 0; i < kMost; ++i) {
        machine.run();
        const Picture& picture = machine.picture();
        if (!belongsToIntro(picture)) {
            if (pictures > 1000) {
                break;  // back on the Workbench
            }
            delete film;
            film = nullptr;
            pictures = 0;
            sound.clear();
            continue;
        }
        part.assign(picture.pixels + kTop * picture.stride, picture.pixels + (kTop + kLines) * picture.stride);
        if (film == nullptr) {
            film = new FilmWriter(out + ".film", picture.width, kLines, static_cast<int>(kPicturesPerSecond));
        }
        film->add(part);
        sound.insert(sound.end(), machine.sound().begin(), machine.sound().end());
        ++pictures;
    }
    const bool good = film != nullptr && film->finish();
    delete film;
    writeWav(out + ".wav", sound);
    std::printf("%d pictures, %zu samples%s\n", pictures, sound.size() / 2, good ? "" : ", not written");
    machine.stop();
    std::filesystem::remove_all(work);
    return good ? 0 : 1;
}
