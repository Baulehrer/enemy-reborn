#include "app/keys.hpp"

#include <libretro.h>

#include <algorithm>
#include <string>

namespace enemy {
namespace {

constexpr int kButtonSource = 1000;
constexpr int kStickSource = 2000;
constexpr int kStickPushed = 12000;
constexpr Uint64 kThinking = 20000;  // milliseconds between two letters of a code

// What the game knows as keys. The others move the joystick.
unsigned keyOf(Action action) {
    switch (action) {
        case Action::pause: return RETROK_p;
        case Action::replay: return RETROK_r;
        case Action::back: return RETROK_BACKSPACE;
        case Action::missions: return RETROK_DELETE;
        case Action::help: return RETROK_INSERT;  // Help on the Amiga
        case Action::title: return RETROK_ESCAPE;
        default: return 0;
    }
}

// The key of the Amiga with this letter or sign, 0 if there is none.
unsigned amigaKey(const SDL_KeyboardEvent& event) {
    // Letters as they are written on the keyboard of the player. All versions of the games count on a German keyboard of
    // the Amiga, the core on an American one: Y and Z change places.
    if (event.key == SDLK_Y || event.key == SDLK_Z) {
        return event.key == SDLK_Y ? RETROK_z : RETROK_y;
    }
    if (event.key >= SDLK_A && event.key <= SDLK_Z) {
        return RETROK_a + (event.key - SDLK_A);
    }
    if (event.scancode >= SDL_SCANCODE_1 && event.scancode <= SDL_SCANCODE_9) {
        return RETROK_1 + static_cast<unsigned>(event.scancode - SDL_SCANCODE_1);
    }
    if (event.scancode >= SDL_SCANCODE_F1 && event.scancode <= SDL_SCANCODE_F9) {  // the shell keeps the others
        return RETROK_F1 + static_cast<unsigned>(event.scancode - SDL_SCANCODE_F1);
    }
    switch (event.scancode) {
        case SDL_SCANCODE_0: return RETROK_0;
        case SDL_SCANCODE_SPACE: return RETROK_SPACE;
        case SDL_SCANCODE_BACKSPACE: return RETROK_BACKSPACE;
        case SDL_SCANCODE_TAB: return RETROK_TAB;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER: return RETROK_RETURN;
        case SDL_SCANCODE_DELETE: return RETROK_DELETE;
        case SDL_SCANCODE_UP: return RETROK_UP;
        case SDL_SCANCODE_DOWN: return RETROK_DOWN;
        case SDL_SCANCODE_LEFT: return RETROK_LEFT;
        case SDL_SCANCODE_RIGHT: return RETROK_RIGHT;
        case SDL_SCANCODE_MINUS: return RETROK_MINUS;
        case SDL_SCANCODE_COMMA: return RETROK_COMMA;
        case SDL_SCANCODE_PERIOD: return RETROK_PERIOD;
        case SDL_SCANCODE_SLASH: return RETROK_SLASH;
        default: return 0;
    }
}

// Besides the keys of the player, as in the versions before.
Action letterAction(SDL_Scancode key) {
    switch (key) {
        case SDL_SCANCODE_W: return Action::up;
        case SDL_SCANCODE_S: return Action::down;
        case SDL_SCANCODE_A: return Action::left;
        case SDL_SCANCODE_D: return Action::right;
        case SDL_SCANCODE_LSHIFT: return Action::fire;
        default: return Action::count;
    }
}

}  // namespace

void Controls::read(const reborn::Settings& settings) {
    const auto load = [&](Bindings& bindings, const Bindings& defaults, const char* name, int end) {
        for (std::size_t i = 0; i < kActions; ++i) {
            const int code = settings.number(name + std::to_string(i), defaults[i]);
            bindings[i] = code >= 0 && code < end ? code : defaults[i];
        }
    };
    load(keys, kDefaultKeys, "key", SDL_SCANCODE_COUNT);
    load(buttons, kDefaultButtons, "button", SDL_GAMEPAD_BUTTON_COUNT);
    lettersForSecond = settings.number("letters", 0) == 1;
}

void Controls::write(reborn::Settings& settings) const {
    for (std::size_t i = 0; i < kActions; ++i) {
        settings.set("key" + std::to_string(i), keys[i]);
        settings.set("button" + std::to_string(i), buttons[i]);
    }
    settings.set("letters", lettersForSecond ? 1 : 0);
}

void Controls::bind(Bindings& bindings, std::size_t action, int code) {
    const auto other = std::find(bindings.begin(), bindings.end(), code);
    if (other != bindings.end()) {
        *other = bindings.at(action);
    }
    bindings.at(action) = code;
}

void Controls::hold(int player, Action action, int source, bool down, Machine& machine) {
    auto& sources = held_[static_cast<std::size_t>(player)][static_cast<std::size_t>(action)];
    const bool before = !sources.empty();
    if (down) {
        sources.insert(source);
        tapped_[static_cast<std::size_t>(player)][static_cast<std::size_t>(action)] = true;
    } else {
        sources.erase(source);
    }
    if (const unsigned key = keyOf(action); key != 0 && before != !sources.empty()) {
        machine.key(key, down);
    }
}

void Controls::handle(const SDL_Event& event, const std::vector<SDL_Gamepad*>& gamepads, Machine& machine) {
    const auto playerOf = [&](SDL_JoystickID id) { return gamepads.size() > 1 && SDL_GetGamepadID(gamepads[0]) != id ? 1 : 0; };
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            const int code = event.key.scancode;
            const bool down = event.key.down;
            if (event.key.repeat) {
                break;
            }
            // A letter is also itself, because the title asks for codes. Other keys only do what the player wants.
            const unsigned key = amigaKey(event.key);
            const bool letter = key >= RETROK_a && key <= RETROK_z;
            bool taken = false;
            // F1 on the title asks for a code. Until something else than a letter comes, letters are only that.
            const Uint64 now = SDL_GetTicks();
            if (down) {
                writing_ = key == RETROK_F1 || (writing_ && now < writtenAt_ + kThinking && (letter || key == RETROK_BACKSPACE));
                writtenAt_ = now;
            }
            if (writing_ && down && letter) {
                typed_[code] = key;
                machine.key(key, true);
                break;
            }
            for (std::size_t i = 0; i < kActions; ++i) {
                if (keys[i] == code) {
                    hold(0, static_cast<Action>(i), code, down, machine);
                    taken = taken || !letter || keyOf(static_cast<Action>(i)) == key;
                }
            }
            if (const Action action = letterAction(event.key.scancode); action != Action::count && std::find(keys.begin(), keys.end(), code) == keys.end() &&
                                                                        (lettersForSecond || action != Action::fire)) {
                hold(lettersForSecond ? 1 : 0, action, code, down, machine);
            }
            if (down && !taken && key != 0) {
                // Where another action has been put, its old key does nothing any more.
                const bool belongs = std::any_of(keys.begin(), keys.end(), [&](const int& bound) {
                    return keyOf(static_cast<Action>(&bound - keys.data())) == key;
                });
                if (!belongs || letter) {
                    typed_[code] = key;
                    machine.key(key, true);
                }
            } else if (const auto held = typed_.find(code); !down && held != typed_.end()) {
                machine.key(held->second, false);
                typed_.erase(held);
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            const int button = event.gbutton.button;
            const int player = playerOf(event.gbutton.which);
            bool found = false;
            for (std::size_t i = 0; i < kActions; ++i) {
                if (buttons[i] == button) {
                    hold(player, static_cast<Action>(i), kButtonSource + button, event.gbutton.down, machine);
                    found = true;
                }
            }
            // The Amiga knew one button. The others at the same place fire as well if nothing else is on them.
            if (!found && (button == SDL_GAMEPAD_BUTTON_EAST || button == SDL_GAMEPAD_BUTTON_WEST || button == SDL_GAMEPAD_BUTTON_SOUTH)) {
                hold(player, Action::fire, kButtonSource + button, event.gbutton.down, machine);
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            const int player = playerOf(event.gaxis.which);
            const int value = event.gaxis.value;
            if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
                hold(player, Action::left, kStickSource, value < -kStickPushed, machine);
                hold(player, Action::right, kStickSource + 1, value > kStickPushed, machine);
            } else if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
                hold(player, Action::up, kStickSource + 2, value < -kStickPushed, machine);
                hold(player, Action::down, kStickSource + 3, value > kStickPushed, machine);
            } else if (event.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
                hold(player, Action::fire, kStickSource + 4, value > kStickPushed, machine);
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_REMOVED: release(machine); break;
        default: break;
    }
}

void Controls::release(Machine& machine) {
    for (auto& player : held_) {
        for (std::size_t i = 0; i < kActions; ++i) {
            const unsigned key = keyOf(static_cast<Action>(i));
            if (!player[i].empty() && key != 0) {
                machine.key(key, false);
            }
            player[i].clear();
        }
    }
    for (const auto& [code, key] : typed_) {
        machine.key(key, false);
    }
    typed_.clear();
    tapped_ = {};
}

void Controls::apply(Machine& machine) {
    for (int player = 0; player < 2; ++player) {
        const auto held = [&](Action action) {
            const auto p = static_cast<std::size_t>(player);
            const auto a = static_cast<std::size_t>(action);
            return !held_[p][a].empty() || tapped_[p][a];
        };
        machine.joystick(player, {held(Action::up), held(Action::down), held(Action::left), held(Action::right), held(Action::fire)});
    }
    tapped_ = {};
}

}  // namespace enemy
