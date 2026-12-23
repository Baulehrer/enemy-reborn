// Enemy Reborn: what the Reborn Kit has to know about the games, and the loop between menu and game.
#include "app/audio.hpp"
#include "app/files.hpp"
#include "app/intro.hpp"
#include "app/keys.hpp"
#include "app/library.hpp"
#include "app/pack.hpp"
#include "app/saves.hpp"

#include <reborn/shell.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace enemy;
using reborn::Text;

constexpr const char* kTitle = "Enemy Reborn";
constexpr int kSlots = 6;
constexpr int kAutosave = 0;  // the slots of the menu follow from 1

// The television of the Amiga: 360 columns with the border, 256 lines. Both games use 320 x 200 in the middle.
constexpr int kWidth = 360;
constexpr int kHeight = 256;
constexpr int kFirstLine = 14;  // of the picture of the core
constexpr int kGameTop = 28;
constexpr int kGameLines = 200;
constexpr int kGameLeft = 20;
constexpr int kGameColumns = 320;

// Loading a game: the picture appears when the drives have been quiet for a while. Enemy 2 makes a long pause earlier.
constexpr int kLoadingLeast = 900;  // pictures
constexpr int kLoadingMost = 4000;
constexpr int kQuiet = 250;
constexpr int kMovesLeast = 100;     // of the heads; both games need several hundred
constexpr int kSystemStarts = 300;  // until then only AROS is to be seen
constexpr int kQuickly = 10;        // pictures of the Amiga for each one shown

struct Arguments {
    std::filesystem::path data;
    std::filesystem::path resources;
    std::vector<std::filesystem::path> disks;
    bool usage = false;
    bool version = false;
};

Arguments readArguments(int argc, char** argv) {
    Arguments arguments;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument == "--data" && i + 1 < argc) {
            arguments.data = argv[++i];
        } else if (argument == "--resources" && i + 1 < argc) {
            arguments.resources = argv[++i];
        } else if (argument == "--version") {
            arguments.version = true;
        } else if (argument.starts_with("-")) {
            arguments.usage = true;
        } else {
            arguments.disks.push_back(std::filesystem::absolute(argument));
        }
    }
    return arguments;
}

// Disks, intro and pictures of the menu: beside the program, or where Linux keeps them.
std::filesystem::path findResources() {
    const char* base = SDL_GetBasePath();
    const std::filesystem::path here = base != nullptr ? std::filesystem::path(reinterpret_cast<const char8_t*>(base)) : std::filesystem::current_path();
    for (const auto& folder : {here / "data", here / ".." / "share" / "enemy-reborn"}) {
        std::error_code error;
        if (std::filesystem::is_directory(folder / "menu", error)) {
            return std::filesystem::weakly_canonical(folder, error);
        }
    }
    throw std::runtime_error("The folder with the data of the game is missing. Please unpack or install the whole package.");
}

reborn::Theme makeTheme(const std::filesystem::path& pictures) {
    reborn::Theme theme;  // the colours of the kit are those of Enemy
    theme.title = kTitle;
    theme.pattern = reborn::Theme::Pattern::stars;
    theme.background = reborn::readPng(pictures / "background.png");
    theme.banner = reborn::readPng(pictures / "banner.png");
    theme.mascot = reborn::readPng(pictures / "mascot.png");
    theme.logo = reborn::readPng(pictures / "logo.png");
    return theme;
}

std::string idOf(Game game) { return game == Game::enemy1 ? "enemy1" : "enemy2"; }
std::string numberOf(Game game) { return game == Game::enemy1 ? "1" : "2"; }

class Application final : public reborn::Port {
public:
    Application(const std::filesystem::path& root, std::filesystem::path resources)
        : root_(root),
          resources_(std::move(resources)),
          library_(resources_ / "disks", root),
          machine_(root / "amiga"),
          screen_(static_cast<std::size_t>(kWidth) * kHeight),
          shell_(*this, makeTheme(resources_ / "menu"), root / "settings.txt", defaults()) {
        controls_.read(shell_.settings());
        library_.preferOwn(shell_.settings().number("ownDisks", 1) != 0);
        applySound();
        shell_.openAt(idOf(Game::enemy1));
    }

    void importDisks(const std::vector<std::filesystem::path>& files) { shell_.import(files); }

    void run() {
        while (true) {
            const reborn::Choice choice = shell_.startMenu();
            if (choice.what != reborn::Choice::What::start) {
                return;
            }
            if (choice.entry == "intro") {
                if (!playIntro()) {
                    return;
                }
                continue;
            }
            tongue_ = tongueOfMenu();
            next_.reset();
            if (choice.entry == "continue") {
                next_ = game(kAutosave);
                if (!next_) {
                    shell_.message({"This game could not be loaded.", "Dieser Spielstand ließ sich nicht laden."});
                    continue;
                }
            } else {
                game_ = choice.entry == idOf(Game::enemy1) ? Game::enemy1 : Game::enemy2;
            }
            SDL_HideCursor();
            Leave leave = Leave::loaded;
            while (leave == Leave::loaded) {
                leave = playOnce();
            }
            SDL_ShowCursor();
            if (leave == Leave::quit) {
                return;
            }
        }
    }

    // --- For the menus --------------------------------------------------------------------------------

    std::vector<reborn::Entry> entries() override {
        std::vector<reborn::Entry> list;
        if (const std::optional<SavedGame>& saved = game(kAutosave); saved && library_.has(saved->game, saved->tongue)) {
            reborn::Entry entry;
            entry.id = "continue";
            entry.title = {"Continue", "Weiterspielen"};
            entry.subtitle = summaryOf(*saved);
            entry.startLabel = {"Continue", "Weiterspielen"};
            entry.cover = picture("cover" + numberOf(saved->game));
            entry.shots = {pictures_[kAutosave], picture("shot" + numberOf(saved->game) + "2")};
            list.push_back(std::move(entry));
        }
        for (const Game game : {Game::enemy1, Game::enemy2}) {
            reborn::Entry entry;
            entry.id = idOf(game);
            entry.title = nameOf(game);
            entry.subtitle = game == Game::enemy1 ? "Tempest of Violence" : "Missing in Action";
            entry.heading = game == Game::enemy1 ? "Enemy: Tempest of Violence" : "Enemy 2: Missing in Action";
            entry.cover = picture("cover" + numberOf(game));
            entry.shots = {picture("shot" + numberOf(game) + "1"), picture("shot" + numberOf(game) + "2")};
            entry.playable = library_.has(game, tongueOfMenu());
            list.push_back(std::move(entry));
        }
        std::error_code error;
        if (std::filesystem::is_regular_file(introFile() += ".film", error)) {
            reborn::Entry entry;
            entry.id = "intro";
            entry.title = "Intro";
            entry.subtitle = "Enemy 1";
            entry.heading = {"The intro of Enemy", "Das Intro von Enemy"};
            entry.status = {"6 minutes · every key leads back", "6 Minuten · jede Taste führt zurück"};
            entry.startLabel = {"Play the intro", "Intro abspielen"};
            entry.cover = picture("intro");
            entry.shots = {picture("intro1"), picture("intro2")};
            list.push_back(std::move(entry));
        }
        return list;
    }

    std::vector<reborn::Disk> disks() override {
        std::vector<reborn::Disk> list;
        for (const Game game : {Game::enemy1, Game::enemy2}) {
            for (const Tongue tongue : {Tongue::german, Tongue::english}) {
                const auto origin = [&](Side side) { return library_.origin({game, tongue, side}); };
                const bool own = origin(Side::a) == Library::Origin::own || origin(Side::b) == Library::Origin::own;
                reborn::Disk disk;
                disk.name = {nameOf(game).english + (tongue == Tongue::german ? ", German" : ", English"),
                             nameOf(game).german + (tongue == Tongue::german ? ", deutsch" : ", englisch")};
                disk.present = library_.has(game, tongue);
                disk.note = !disk.present ? Text() : own ? Text("Your own disks", "Deine eigenen Disketten") : Text("Included", "Mitgeliefert");
                list.push_back(std::move(disk));
            }
        }
        return list;
    }

    std::vector<reborn::ImportNote> import(const std::vector<std::filesystem::path>& paths) override {
        std::vector<reborn::ImportNote> list;
        for (const ImportNote& note : library_.import(paths)) {
            const std::string file = utf8(note.source.filename());
            const Text what = describe(note);
            const bool good = note.result == ImportNote::Result::added || note.result == ImportNote::Result::included;
            list.push_back({good, good ? what : Text(file + ": " + what.english, file + ": " + what.german)});
        }
        if (list.empty()) {
            list.push_back({false, {"There are no disks (ADF) in this folder", "In diesem Ordner sind keine Disketten (ADF)"}});
        }
        keepDiskChoice();
        return list;
    }

    Text diskHelp() override {
        return {"Both games are included, with the permission of their author. Your own disks of version 2.0 can be loaded as well, as "
                "images (ADF). They are used instead and stay unchanged; under Settings you can go back to the included ones.",
                "Beide Spiele sind dabei, mit Erlaubnis ihres Autors. Du kannst auch deine eigenen Disketten der Version 2.0 laden, als "
                "Abbilder (ADF). Sie werden dann stattdessen benutzt und bleiben unverändert; in den Einstellungen kommst du zu den mitgelieferten zurück."};
    }

    std::vector<reborn::Control> controls() override {
        static const std::array<Text, kActions> names = {{{"Up, climb, use", "Hoch, klettern, benutzen"},
                                                          {"Down, crouch, pick up", "Runter, ducken, aufheben"},
                                                          {"Left", "Nach links"},
                                                          {"Right", "Nach rechts"},
                                                          {"Fire", "Feuer"},
                                                          {"Pause", "Pause"},
                                                          {"Replay", "Wiederholung"},
                                                          {"Back to the last marker", "Zurück zum letzten Markierer"},
                                                          {"Show open orders", "Offene Aufträge zeigen"},
                                                          {"Help", "Hilfe"},
                                                          {"Back to the title", "Zurück zum Titelbild"}}};
        std::vector<reborn::Control> list;
        for (std::size_t i = 0; i < kActions; ++i) {
            reborn::Control control;
            control.action = names[i];
            control.key = [this, i] { return reborn::keyName(static_cast<SDL_Scancode>(controls_.keys[i]), shell_.language()); };
            control.button = [this, i] { return reborn::buttonName(static_cast<SDL_GamepadButton>(controls_.buttons[i])); };
            control.setKey = [this, i](SDL_Scancode key) { bind(controls_.keys, i, key); };
            control.setButton = [this, i](SDL_GamepadButton button) { bind(controls_.buttons, i, button); };
            list.push_back(std::move(control));
        }
        return list;
    }

    void resetControls() override {
        controls_.keys = kDefaultKeys;
        controls_.buttons = kDefaultButtons;
        keepControls();
    }

    std::vector<reborn::Option> options() override {
        std::vector<reborn::Option> list;
        reborn::Option loading;
        loading.label = {"Loading screens", "Ladebilder"};
        loading.choices = {{"Skip", "Überspringen"}, {"Show", "Zeigen"}};
        loading.get = [this] { return shell_.settings().number("loading", 0); };
        loading.set = [this](int value) {
            shell_.settings().set("loading", value);
            shell_.settingsChanged();
        };
        list.push_back(std::move(loading));
        reborn::Option letters;
        letters.label = {"Keys W A S D", "Tasten W A S D"};
        letters.choices = {{"Player 1", "Spieler 1"}, {"Player 2, fire: left Shift", "Spieler 2, Feuer: Umschalt links"}};
        letters.get = [this] { return controls_.lettersForSecond ? 1 : 0; };
        letters.set = [this](int value) {
            controls_.release(machine_);
            controls_.lettersForSecond = value == 1;
            keepControls();
        };
        list.push_back(std::move(letters));
        if (!running_ && library_.hasOwn()) {
            reborn::Option own;
            own.label = {"Disks", "Disketten"};
            own.choices = {{"Included", "Mitgeliefert"}, {"My own", "Meine eigenen"}};
            own.get = [this] { return library_.prefersOwn() ? 1 : 0; };
            own.set = [this](int value) {
                library_.preferOwn(value == 1);
                keepDiskChoice();
            };
            list.push_back(std::move(own));
        }
        return list;
    }

    std::vector<Text> about() override {
        return {{std::string(kTitle) + " " ENEMY_VERSION},
                {"\"Enemy: Tempest of Violence\" and \"Enemy 2: Missing in Action\" by André Wüthrich, Anachronia. The games run unchanged on an "
                 "emulated Amiga 1200 inside of this program. They are included with the permission of their author.",
                 "„Enemy: Tempest of Violence“ und „Enemy 2: Missing in Action“ von André Wüthrich, Anachronia. Die Spiele laufen unverändert "
                 "auf einem nachgebildeten Amiga 1200 in diesem Programm. Sie sind mit Erlaubnis ihres Autors enthalten."},
                {"The Amiga comes from UAE (PUAE of the libretro project, GPL 2) with the free system AROS instead of a Kickstart. Thanks to everybody "
                 "who works on them. Sound of the intro: stb_vorbis by Sean Barrett.",
                 "Der Amiga stammt aus UAE (PUAE des libretro-Projekts, GPL 2) mit dem freien System AROS statt eines Kickstarts. Danke an alle, "
                 "die daran arbeiten. Ton des Intros: stb_vorbis von Sean Barrett."}};
    }

    std::vector<reborn::Link> links() override {
        return {{{"Manual (German, PDF)", "Handbuch (PDF)"}, utf8(resources_ / "enemy-handbuch-de.pdf")}};
    }

    Abilities abilities() override {
        Abilities can;
        can.languageInGame = false;
        can.folders = true;
        return can;
    }

    std::vector<reborn::Slot> slots() override {
        std::vector<reborn::Slot> list;
        for (int slot = 1; slot <= kSlots; ++slot) {
            reborn::Slot entry;
            entry.title = {"Slot " + std::to_string(slot), "Platz " + std::to_string(slot)};
            entry.writable = running_;
            if (const std::optional<SavedGame>& saved = game(slot)) {
                entry.used = true;
                entry.detail = summaryOf(*saved);
                entry.picture = pictures_[slot];
            }
            list.push_back(std::move(entry));
        }
        return list;
    }

    bool save(int index) override { return running_ && write(index + 1); }

    bool load(int index) override {
        const std::optional<SavedGame>& saved = game(index + 1);
        if (!saved || !library_.has(saved->game, saved->tongue)) {
            return false;
        }
        next_ = saved;
        return true;
    }

    void settingsChanged() override { applySound(); }

private:
    enum class Leave { startMenu, loaded, quit };

    [[nodiscard]] static reborn::Settings defaults() {
        reborn::Settings settings;
        settings.language = reborn::systemLanguage();
        settings.format = reborn::Format::wide;  // that is what both games look like
        return settings;
    }

    [[nodiscard]] static Text describe(const ImportNote& note) {
        const Text disk = {nameOf(note.kind.game).english + (note.kind.tongue == Tongue::german ? ", German" : ", English") + (note.kind.side == Side::a ? ", disk A" : ", disk B"),
                           nameOf(note.kind.game).german + (note.kind.tongue == Tongue::german ? ", deutsch" : ", englisch") + (note.kind.side == Side::a ? ", Diskette A" : ", Diskette B")};
        switch (note.result) {
            case ImportNote::Result::included: return {disk.english + ": the same as the included one", disk.german + ": gleicht der mitgelieferten"};
            case ImportNote::Result::added: return {disk.english + " is ready", disk.german + " ist bereit"};
            case ImportNote::Result::unknown: return {"an unknown version of Enemy; version 2.0 is needed", "eine unbekannte Fassung von Enemy; gebraucht wird Version 2.0"};
            case ImportNote::Result::notEnemy: return {"not a disk of Enemy", "keine Diskette von Enemy"};
            case ImportNote::Result::unreadable: return {"could not be read or copied", "ließ sich nicht lesen oder kopieren"};
        }
        return {};
    }

    [[nodiscard]] Text summaryOf(const SavedGame& saved) const {
        const Text when = timeOf(saved);
        const bool foreign = saved.tongue != tongueOfMenu();  // the usual case needs no words
        return {nameOf(saved.game).english + (foreign ? (saved.tongue == Tongue::german ? ", German · " : ", English · ") : " · ") + when.english,
                nameOf(saved.game).german + (foreign ? (saved.tongue == Tongue::german ? ", deutsch · " : ", englisch · ") : " · ") + when.german};
    }

    [[nodiscard]] Tongue tongueOfMenu() const { return language() == reborn::Language::german ? Tongue::german : Tongue::english; }
    [[nodiscard]] reborn::Language language() const { return const_cast<reborn::Shell&>(shell_).language(); }
    [[nodiscard]] std::filesystem::path introFile() const { return resources_ / "intro" / (tongueOfMenu() == Tongue::german ? "de" : "en"); }

    void applySound() {
        audio_.volume(shell_.settings().volume);
        machine_.stereo(shell_.settings().stereo);
    }

    void bind(Bindings& bindings, std::size_t action, int code) {
        controls_.release(machine_);
        Controls::bind(bindings, action, code);
        keepControls();
    }

    void keepControls() {
        controls_.write(shell_.settings());
        shell_.settingsChanged();
    }

    void keepDiskChoice() {
        shell_.settings().set("ownDisks", library_.prefersOwn() ? 1 : 0);
        shell_.settingsChanged();
    }

    const reborn::Image& picture(const std::string& name) {
        const auto found = menuPictures_.find(name);
        return found != menuPictures_.end() ? found->second : menuPictures_[name] = reborn::readPng(resources_ / "menu" / (name + ".png"));
    }

    // --- The screen -----------------------------------------------------------------------------------

    // Takes over a picture whose first line belongs to this line of the screen.
    void take(const std::uint32_t* pixels, int width, int height, int stride, int line) {
        std::fill(screen_.begin(), screen_.end(), 0U);
        const int columns = std::min(width, kWidth);
        for (int y = std::max(0, line); y < std::min(kHeight, line + height); ++y) {
            std::copy_n(pixels + static_cast<std::ptrdiff_t>(y - line) * stride, columns, screen_.begin() + static_cast<std::ptrdiff_t>(y) * kWidth);
        }
    }

    // The lines used by the games are almost as wide as 16:9. With a little of the border they fill it exactly.
    void show() {
        reborn::Frame frame;
        frame.pixels = screen_.data();
        frame.width = kWidth;
        frame.height = kHeight;
        switch (shell_.settings().format) {
            case reborn::Format::original: frame.part = {kGameLeft, 0, kGameColumns, kHeight}; break;
            case reborn::Format::pixel: frame.part = {kGameLeft, kGameTop, kGameColumns, kGameLines}; break;
            case reborn::Format::wide: {
                const float columns = static_cast<float>(kGameLines) * 16.0F / 9.0F / frame.pixelAspect;
                frame.part = {(static_cast<float>(kWidth) - columns) / 2, kGameTop, columns, kGameLines};
                break;
            }
        }
        shell_.show(frame);
    }

    [[nodiscard]] reborn::Image smallPicture() const {
        reborn::Image image(kGameColumns, kGameLines);
        for (int y = 0; y < kGameLines; ++y) {
            for (int x = 0; x < kGameColumns; ++x) {
                image.at(x, y) = screen_[static_cast<std::size_t>((y + kGameTop) * kWidth + x + kGameLeft)] | 0xFF000000U;
            }
        }
        return image;
    }

    // Returns false if the program is to end.
    bool playIntro() {
        Intro intro(introFile());
        audio_.clear();
        shell_.keepMenuKeys(true);
        SDL_HideCursor();
        bool on = true;
        while (on && !shell_.wantsQuit()) {
            const bool waits = !shell_.focused() && shell_.settings().pauseInBackground;
            audio_.pause(waits);
            if (!waits) {
                if (!intro.next()) {
                    break;
                }
                const FilmReader& film = intro.film();
                take(film.pixels().data(), film.width(), film.height(), film.width(), kGameTop);
                audio_.play(intro.sound(shell_.settings().stereo));
            }
            show();
            shell_.pace(kPicturesPerSecond);
            SDL_Event event;
            while (shell_.next(event)) {
                on = on && !((event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
                             event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_FINGER_DOWN);
            }
        }
        SDL_ShowCursor();
        shell_.keepMenuKeys(false);
        audio_.pause(false);
        audio_.clear();
        return !shell_.wantsQuit();
    }

    // --- Saved games ----------------------------------------------------------------------------------

    [[nodiscard]] std::filesystem::path slotFile(int slot, const char* ending) const {
        return root_ / "saves" / ((slot == kAutosave ? "continue" : "slot-" + std::to_string(slot)) + ending);
    }

    const std::optional<SavedGame>& game(int slot) {
        const auto found = games_.find(slot);
        if (found != games_.end()) {
            return found->second;
        }
        pictures_[slot] = reborn::readPng(slotFile(slot, ".png"));
        return games_[slot] = readGame(slotFile(slot, ".state"));
    }

    bool write(int slot) {
        SavedGame saved{game_, tongue_, 0, machine_.save()};
        SDL_Time now = 0;
        SDL_GetCurrentTime(&now);
        saved.when = SDL_NS_TO_SECONDS(now);
        if (saved.state.empty() || !writeGame(slotFile(slot, ".state"), saved)) {
            SDL_Log("The game could not be saved.");
            return false;
        }
        pictures_[slot] = smallPicture();
        reborn::writePng(pictures_[slot], slotFile(slot, ".png"));
        games_[slot] = std::move(saved);
        return true;
    }

    // --- The running game -----------------------------------------------------------------------------

    Leave playOnce() {
        const std::optional<SavedGame> from = std::exchange(next_, std::nullopt);
        if (from) {
            game_ = from->game;
            tongue_ = from->tongue;
        }
        audio_.clear();
        controls_.release(machine_);
        const std::optional<Disks> disks = library_.prepare(game_, tongue_);
        if (!disks || !machine_.start(*disks)) {
            shell_.message({"The Amiga could not be started.", "Der Amiga ließ sich nicht starten."});
            return Leave::startMenu;
        }
        Leave leave = Leave::startMenu;
        played_ = from.has_value();
        if (from ? machine_.load(from->state) : loadGame(leave)) {
            running_ = true;
            while (picture(leave)) {
            }
            running_ = false;
        } else if (from) {
            shell_.message({"This game could not be loaded.", "Dieser Spielstand ließ sich nicht laden."});
        }
        controls_.release(machine_);
        machine_.stop();
        audio_.clear();
        return leave;
    }

    // From switching on to the title. Afterwards the title is kept, so the next start takes no time.
    bool loadGame(Leave& leave) {
        const bool quickly = shell_.settings().number("loading", 0) == 0;
        const std::filesystem::path file = root_ / "cache" / (idOf(game_) + (tongue_ == Tongue::german ? "-de" : "-en") + ".title");
        const std::int64_t mark = library_.mark(game_, tongue_);
        if (quickly) {
            if (const std::optional<SavedGame> title = readGame(file); title && title->when == mark && machine_.load(title->state)) {
                return true;
            }
        }
        int where = -1, quiet = 0, moves = 0, pictures = 0;
        while (pictures < kLoadingMost && (pictures < kLoadingLeast || quiet < kQuiet)) {
            const bool fast = quickly || pictures < kSystemStarts;
            for (int i = 0; i < (fast ? kQuickly : 1); ++i, ++pictures) {
                machine_.run();
                const int now = machine_.track(0) * 256 + machine_.track(1);
                moves += now == where ? 0 : 1;
                quiet = now == where ? quiet + 1 : 0;
                where = now;
            }
            if (!machine_.running()) {
                shell_.message({"The Amiga has stopped.", "Der Amiga ist stehen geblieben."});
                return false;
            }
            takeMachine();
            if (pictures < kSystemStarts || !borderIsBlack()) {
                std::fill(screen_.begin(), screen_.end(), 0U);  // the system is not part of the game
            }
            if (!fast) {
                audio_.play(machine_.sound());
            }
            show();
            shell_.pace(kPicturesPerSecond);
            SDL_Event event;
            while (shell_.next(event)) {
            }
            if (shell_.wantsQuit()) {
                leave = Leave::quit;
                return false;
            }
            if (shell_.wantsMenu() && shell_.focused()) {
                return false;  // back to the start menu
            }
        }
        if (moves < kMovesLeast) {
            shell_.message({"The disks of this game do not start.", "Die Disketten dieses Spiels starten nicht."});
            return false;
        }
        if (!writeGame(file, {game_, tongue_, mark, machine_.save()})) {
            SDL_Log("The title could not be kept.");
        }
        return true;
    }

    void takeMachine() {
        const Picture& now = machine_.picture();
        take(now.pixels, now.width, now.height, now.stride, -kFirstLine);
    }

    [[nodiscard]] bool borderIsBlack() const {
        return std::all_of(screen_.begin(), screen_.begin() + static_cast<std::ptrdiff_t>(kGameTop - 2) * kWidth, [](std::uint32_t colour) { return (colour & 0xFFFFFFU) == 0; });
    }

    // Returns false to end the game.
    bool picture(Leave& leave) {
        controls_.apply(machine_);
        machine_.run();
        if (!machine_.running()) {
            shell_.message({"The Amiga has stopped.", "Der Amiga ist stehen geblieben."});
            return false;
        }
        takeMachine();
        audio_.play(machine_.sound());
        show();
        shell_.pace(kPicturesPerSecond);
        SDL_Event event;
        while (shell_.next(event)) {
            played_ = played_ || event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            controls_.handle(event, shell_.gamepads(), machine_);
        }
        if (shell_.wantsQuit()) {
            keepForLater();
            leave = Leave::quit;
            return false;
        }
        return !shell_.wantsMenu() || menu(leave);
    }

    void keepForLater() {
        if (played_) {  // the title alone is not worth it
            write(kAutosave);
        }
    }

    bool menu(Leave& leave) {
        audio_.pause(true);
        controls_.release(machine_);
        controls_.apply(machine_);
        keepForLater();
        next_.reset();
        const reborn::Choice choice = shell_.pauseMenu();
        audio_.pause(false);
        if (choice.what == reborn::Choice::What::quit) {
            leave = Leave::quit;
            return false;
        }
        if (choice.what == reborn::Choice::What::startMenu) {
            leave = Leave::startMenu;
            return false;
        }
        if (next_) {
            leave = Leave::loaded;
            return false;
        }
        SDL_HideCursor();
        return true;
    }

    std::filesystem::path root_;
    std::filesystem::path resources_;
    Library library_;
    Machine machine_;
    Audio audio_;
    Controls controls_;
    std::map<std::string, reborn::Image> menuPictures_;
    std::map<int, std::optional<SavedGame>> games_;
    std::map<int, reborn::Image> pictures_;
    std::vector<std::uint32_t> screen_;
    Game game_ = Game::enemy1;
    Tongue tongue_ = Tongue::german;
    bool running_ = false;
    bool played_ = false;             // the player has done something
    std::optional<SavedGame> next_;  // to go on with
    reborn::Shell shell_;
};

}  // namespace

int main(int argc, char** argv) {
    const Arguments arguments = readArguments(argc, argv);
    if (arguments.version) {
        std::cout << kTitle << " " ENEMY_VERSION "\n";
        return 0;
    }
    if (arguments.usage) {
        std::cout << "Usage: enemy-reborn [--data FOLDER] [--resources FOLDER] [DISK...]\n"
                     "Disks are imported before the game starts. FOLDER replaces the place where the game keeps its\n"
                     "settings and saved games, or the one with its disks and pictures.\n";
        return 2;
    }
    SDL_SetAppMetadata(kTitle, ENEMY_VERSION, "enemy-reborn");
    int result = 0;
    try {
        const std::filesystem::path root = std::filesystem::absolute(arguments.data.empty() ? reborn::userFolder("enemy-reborn") : arguments.data);
        const std::filesystem::path resources = arguments.resources.empty() ? findResources() : std::filesystem::absolute(arguments.resources);
        std::filesystem::create_directories(root);
        Application application(root, resources);
        if (!arguments.disks.empty()) {
            application.importDisks(arguments.disks);
        }
        application.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kTitle, error.what(), nullptr);
        result = 1;
    }
    SDL_Quit();
    return result;
}
