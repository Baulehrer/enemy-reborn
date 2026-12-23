// Keys and gamepads of the players, turned into the two joysticks and the keyboard of the Amiga.
#pragma once

#include "machine/machine.hpp"

#include <reborn/settings.hpp>

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <map>
#include <set>
#include <vector>

namespace enemy {

enum class Action { up, down, left, right, fire, pause, replay, back, missions, help, title, count };
inline constexpr std::size_t kActions = static_cast<std::size_t>(Action::count);
using Bindings = std::array<int, kActions>;

inline constexpr Bindings kDefaultKeys{SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT,      SDL_SCANCODE_RIGHT,  SDL_SCANCODE_SPACE, SDL_SCANCODE_P,
                                       SDL_SCANCODE_R,  SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_DELETE, SDL_SCANCODE_H, SDL_SCANCODE_HOME};
inline constexpr Bindings kDefaultButtons{SDL_GAMEPAD_BUTTON_DPAD_UP,       SDL_GAMEPAD_BUTTON_DPAD_DOWN,     SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                                          SDL_GAMEPAD_BUTTON_DPAD_RIGHT,    SDL_GAMEPAD_BUTTON_SOUTH,         SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
                                          SDL_GAMEPAD_BUTTON_BACK,          SDL_GAMEPAD_BUTTON_LEFT_STICK,    SDL_GAMEPAD_BUTTON_NORTH,
                                          SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_STICK};

class Controls {
public:
    Bindings keys = kDefaultKeys;
    Bindings buttons = kDefaultButtons;
    bool lettersForSecond = false;  // W, A, S, D and the left shift key move the second player instead of the first

    void read(const reborn::Settings& settings);
    void write(reborn::Settings& settings) const;
    // An action that had the key before gets the old one.
    static void bind(Bindings& bindings, std::size_t action, int code);

    // The first gamepad belongs to the first player, the second one to the second.
    void handle(const SDL_Event& event, const std::vector<SDL_Gamepad*>& gamepads, Machine& machine);
    void release(Machine& machine);  // everything, for example before a menu
    void apply(Machine& machine);    // to the joysticks, once for every picture

private:
    void hold(int player, Action action, int source, bool down, Machine& machine);

    std::array<std::array<std::set<int>, kActions>, 2> held_;  // by which keys and buttons
    std::array<std::array<bool, kActions>, 2> tapped_{};       // since the last picture, perhaps already let go
    std::map<int, unsigned> typed_;                            // other keys that are down, and what the Amiga got for them
    bool writing_ = false;                                     // a code
    Uint64 writtenAt_ = 0;
};

}  // namespace enemy
