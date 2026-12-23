#include "machine/machine.hpp"

#include <libretro.h>

#include <algorithm>
#include <array>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

extern "C" int enemy_drive_track(int drive);

namespace enemy {
namespace {

std::string utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

// What the core asks for by itself. It has no pointer to an object, so all of this is global.
struct Host {
    std::string folder;
    std::map<std::string, std::string> options;
    bool optionsChanged = false;
    bool failed = false;
    std::vector<std::uint32_t> pixels;
    Picture picture;
    std::vector<std::int16_t> sound;
    std::array<unsigned, 2> pads{};
    retro_keyboard_event_t keyboard = nullptr;
};

Host* host = nullptr;

void log(retro_log_level level, const char* format, ...) {
    static const bool wanted = std::getenv("ENEMY_LOG") != nullptr;
    if (!wanted || level < RETRO_LOG_INFO) {
        return;
    }
    std::va_list list;
    va_start(list, format);
    std::vfprintf(stderr, format, list);
    va_end(list);
}

bool environment(unsigned command, void* data) {
    switch (command) {
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
            return *static_cast<const retro_pixel_format*>(data) == RETRO_PIXEL_FORMAT_XRGB8888;
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        case RETRO_ENVIRONMENT_GET_CORE_ASSETS_DIRECTORY:
            *static_cast<const char**>(data) = host->folder.c_str();
            return true;
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: static_cast<retro_log_callback*>(data)->log = log; return true;
        case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *static_cast<unsigned*>(data) = 2; return true;
        case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
        case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL: {
            // Only the defaults are of interest. Ours are already there and stay.
            const auto* list = command == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2
                                   ? static_cast<const retro_core_options_v2*>(data)
                                   : static_cast<const retro_core_options_v2_intl*>(data)->us;
            for (const auto* option = list->definitions; option != nullptr && option->key != nullptr; ++option) {
                if (option->default_value != nullptr) {
                    host->options.try_emplace(option->key, option->default_value);
                }
            }
            return true;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE: {
            auto* variable = static_cast<retro_variable*>(data);
            const auto found = host->options.find(variable->key);
            variable->value = found == host->options.end() ? nullptr : found->second.c_str();
            return variable->value != nullptr;
        }
        case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
            *static_cast<bool*>(data) = std::exchange(host->optionsChanged, false);
            return true;
        case RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK:
            host->keyboard = static_cast<const retro_keyboard_callback*>(data)->callback;
            return true;
        case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        case RETRO_ENVIRONMENT_SET_GEOMETRY:
        case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: return true;
        case RETRO_ENVIRONMENT_SHUTDOWN: host->failed = true; return true;
        default: return false;
    }
}

void takePicture(const void* data, unsigned width, unsigned height, std::size_t pitch) {
    if (data == nullptr) {
        return;  // the same picture again
    }
    host->pixels.resize(static_cast<std::size_t>(width) * height);
    for (unsigned y = 0; y < height; ++y) {
        const auto* line = reinterpret_cast<const std::uint32_t*>(static_cast<const char*>(data) + y * pitch);
        std::copy_n(line, width, host->pixels.begin() + static_cast<std::ptrdiff_t>(y) * width);
    }
    host->picture = {host->pixels.data(), static_cast<int>(width), static_cast<int>(height), static_cast<int>(width)};
}

std::size_t takeSound(const std::int16_t* data, std::size_t frames) {
    host->sound.insert(host->sound.end(), data, data + 2 * frames);
    return frames;
}

void takeOneSound(std::int16_t left, std::int16_t right) {
    host->sound.push_back(left);
    host->sound.push_back(right);
}

std::int16_t giveInput(unsigned port, unsigned device, unsigned /*index*/, unsigned id) {
    if (port >= host->pads.size() || (device & RETRO_DEVICE_MASK) != RETRO_DEVICE_JOYPAD) {
        return 0;  // keys arrive as events
    }
    return static_cast<std::int16_t>(id == RETRO_DEVICE_ID_JOYPAD_MASK ? host->pads[port] : host->pads[port] >> id & 1U);
}

}  // namespace

// The games look at the keyboard once in a picture at most and see one key. So only one key changes in a picture, and it
// stays down or up for some pictures, also when it was only tapped.
constexpr int kKeyPictures = 3;

struct Machine::Impl {
    struct KeyChange {
        unsigned code;
        bool down;
    };

    std::filesystem::path folder;
    Host host;
    bool running = false;
    std::vector<KeyChange> changes;          // of the keys, not passed on yet
    std::map<unsigned, int> sinceKeyChange;  // pictures, for keys that changed just now

    void passKeys() {
        for (auto key = sinceKeyChange.begin(); key != sinceKeyChange.end();) {
            key = ++key->second >= kKeyPictures ? sinceKeyChange.erase(key) : std::next(key);
        }
        const auto next = std::find_if(changes.begin(), changes.end(), [&](const KeyChange& change) { return !sinceKeyChange.contains(change.code); });
        if (next != changes.end()) {
            host.keyboard(next->down, next->code, 0, 0);
            sinceKeyChange[next->code] = 0;
            changes.erase(next);
        }
    }
};

Machine::Machine(std::filesystem::path folder, std::filesystem::path kickstarts) : impl_(std::make_unique<Impl>()) {
    if (host != nullptr) {
        throw std::logic_error("There can be only one Amiga.");
    }
    std::filesystem::create_directories(folder);
    impl_->folder = std::filesystem::absolute(folder);
    impl_->host.folder = utf8(kickstarts.empty() ? impl_->folder : std::filesystem::absolute(kickstarts));
    impl_->host.options = {
        {"puae_model", "A1200"},
        {"puae_kickstart", kickstarts.empty() ? "aros" : "auto"},
        {"puae_fastmem_size", "2"},
        {"puae_floppy_speed", "0"},  // the disks as fast as they can be read
        {"puae_floppy_multidrive", "enabled"},
        {"puae_floppy_write_protection", "enabled"},
        {"puae_floppy_sound", "100"},  // counts backwards: silent
        {"puae_gfx_colors", "24bit"},
        {"puae_video_resolution", "lores"},
        {"puae_video_vresolution", "single"},
        {"puae_analogmouse", "disabled"},
        {"puae_physicalmouse", "disabled"},
        {"puae_physical_keyboard_pass_through", "enabled"},
        // Nothing of the core itself on the picture.
        {"puae_mapper_vkbd", "---"},
        {"puae_mapper_statusbar", "---"},
        {"puae_mapper_mouse_toggle", "---"},
        {"puae_mapper_reset", "---"},
        {"puae_mapper_select", "---"},
        {"puae_mapper_start", "---"},
        {"puae_mapper_aspect_ratio_toggle", "---"},
        {"puae_mapper_crop_toggle", "---"},
    };
    host = &impl_->host;
    retro_set_environment(environment);
    retro_set_video_refresh(takePicture);
    retro_set_audio_sample(takeOneSound);
    retro_set_audio_sample_batch(takeSound);
    retro_set_input_poll([] {});
    retro_set_input_state(giveInput);
}

Machine::~Machine() {
    stop();
    host = nullptr;
}

bool Machine::start(const Disks& disks) {
    stop();
    // The core works in the folder of the disks. Then its states only know their names, and saved games survive a move of
    // the folder; also no letter of its path can be misunderstood.
    const std::string list = "./disks.m3u";
    std::error_code error;
    std::filesystem::current_path(disks.a.parent_path(), error);
    if (error) {
        return false;
    }
    {
        std::ofstream out(list, std::ios::binary | std::ios::trunc);
        out << utf8(disks.a.filename()) << '\n' << utf8(disks.b.filename()) << '\n';
        if (!out) {
            return false;
        }
    }
    impl_->host.failed = false;
    impl_->host.pads = {};
    impl_->host.sound.clear();
    retro_init();
    retro_game_info game{};
    game.path = list.c_str();
    if (!retro_load_game(&game) || impl_->host.failed) {
        retro_deinit();
        return false;
    }
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);
    impl_->running = true;
    return true;
}

void Machine::stop() {
    impl_->changes.clear();
    impl_->sinceKeyChange.clear();
    if (std::exchange(impl_->running, false)) {
        retro_unload_game();
        retro_deinit();
    }
}

bool Machine::running() const { return impl_->running && !impl_->host.failed; }

void Machine::run() {
    impl_->host.sound.clear();
    if (running()) {
        impl_->passKeys();
        retro_run();
    }
}

const Picture& Machine::picture() const { return impl_->host.picture; }

std::span<const std::int16_t> Machine::sound() const { return impl_->host.sound; }

int Machine::track(int drive) const { return enemy_drive_track(drive); }

void Machine::joystick(int player, const Joystick& joystick) {
    unsigned pad = 0;
    const auto set = [&](bool pushed, unsigned button) { pad |= pushed ? 1U << button : 0U; };
    set(joystick.up, RETRO_DEVICE_ID_JOYPAD_UP);
    set(joystick.down, RETRO_DEVICE_ID_JOYPAD_DOWN);
    set(joystick.left, RETRO_DEVICE_ID_JOYPAD_LEFT);
    set(joystick.right, RETRO_DEVICE_ID_JOYPAD_RIGHT);
    set(joystick.fire, RETRO_DEVICE_ID_JOYPAD_B);
    impl_->host.pads.at(static_cast<std::size_t>(player)) = pad;
}

void Machine::key(unsigned code, bool down) {
    if (running() && impl_->host.keyboard != nullptr) {
        impl_->changes.push_back({code, down});
    }
}

void Machine::stereo(int percent) {
    const std::string value = std::to_string(std::clamp((percent + 5) / 10, 0, 10) * 10) + "%";
    std::string& option = impl_->host.options["puae_sound_stereo_separation"];
    if (option != value) {
        option = value;
        impl_->host.optionsChanged = true;
    }
}

Bytes Machine::save() const {
    if (!running()) {
        return {};
    }
    Bytes state(retro_serialize_size());
    return retro_serialize(state.data(), state.size()) ? state : Bytes{};
}

bool Machine::load(std::span<const std::uint8_t> state) {
    return running() && !state.empty() && retro_unserialize(state.data(), state.size());
}

}  // namespace enemy
