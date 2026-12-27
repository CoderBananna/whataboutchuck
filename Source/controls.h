// Air Combat host input. Call on SDL's event thread, after SDL_Init and
// before SDL_Quit. The DOS program still performs its own calibration.
// steering.h is the original filter from Flight Deck 2.1.4's scenery host.
#pragma once
#include <SDL2/SDL.h>
#include <cstdint>
#include <cstring>
#include <string>
#include "DOSBox/libretro.h"
#include "steering.h"

namespace controls {
namespace detail {
using KeySink = void (*)(int, bool);
constexpr int scan[] = {RETROK_UP, RETROK_RIGHT, RETROK_DOWN, RETROK_LEFT,
                        RETROK_RETURN, RETROK_ESCAPE};
struct Device {
    SDL_GameController* pad = nullptr;
    SDL_Joystick* stick = nullptr; // borrowed from pad when pad != nullptr
    SDL_JoystickID id = -1;
    SDL_JoystickGUID guid{};
    std::string serial, label;
    bool identified = false;
    int index = -1;
    bool enabled = false, assist = false, invert = false;
    int zone = 0;
    FlightStick filter{};
    int16_t raw[2]{}, out[2]{};
    bool fire[2]{}, triggers[2]{};
    unsigned held = 0;
    Uint32 retry = 0;
};
inline Device d;
inline KeySink sink = nullptr;

inline std::string clean(const char* s) {
    std::string label = s && *s ? s : "Joystick";
    for (char& c : label) if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return label;
}

inline void send(unsigned mask) {
    if (!sink) return;
    unsigned delta = d.held ^ mask;
    d.held = mask;
    for (unsigned i = 0; i < sizeof(scan)/sizeof(scan[0]); ++i)
        if (delta & (1u << i)) sink(scan[i], (mask & (1u << i)) != 0);
}

inline void neutral() {
    send(0);
    d.filter = {};
    for (int i = 0; i < 2; ++i) {
        d.raw[i] = d.out[i] = 0;
        d.triggers[i] = d.fire[i] = false;
    }
}

inline void detach() {
    neutral();
    if (d.pad) SDL_GameControllerClose(d.pad);
    else if (d.stick) SDL_JoystickClose(d.stick);
    d.pad = nullptr;
    d.stick = nullptr;
    d.id = -1;
    d.label.clear();
}

inline bool attach(int i) {
    // Index identifies the player's choice at launch only. Once connected,
    // SDL renumbers devices on removal. Match the original device on return.
    if (!d.identified && d.index >= 0 && i != d.index) return false;
    SDL_JoystickGUID guid = SDL_JoystickGetDeviceGUID(i);
    if (d.identified && std::memcmp(&guid, &d.guid, sizeof guid) != 0) return false;
    auto pad = SDL_IsGameController(i) ? SDL_GameControllerOpen(i) : nullptr;
    auto stick = pad ? SDL_GameControllerGetJoystick(pad) : SDL_JoystickOpen(i);
    const char* serial = stick ? SDL_JoystickGetSerial(stick) : nullptr;
    if (!stick || (!d.serial.empty() && (!serial || d.serial != serial))) {
        if (pad) SDL_GameControllerClose(pad);
        else if (stick) SDL_JoystickClose(stick);
        return false;
    }
    d.pad = pad;
    d.stick = stick;
    d.guid = guid;
    d.serial = serial ? serial : "";
    d.id = SDL_JoystickInstanceID(stick);
    d.label = clean(SDL_JoystickName(stick));
    d.identified = true;
    return true;
}

inline void find() {
    const int n = SDL_NumJoysticks();
    for (int i = 0; i < n; ++i) if (attach(i)) break;
    d.retry = SDL_GetTicks() + 500;
}

inline bool trigger(int i, SDL_GameControllerAxis which) {
    const int v = SDL_GameControllerGetAxis(d.pad, which);
    d.triggers[i] = v >= (d.triggers[i] ? 8192 : 16384);
    return d.triggers[i];
}

inline unsigned sample() {
    // Hat bits and the first four entries in scan use the same ordering.
    if (!d.pad) {
        for (int i = 0; i < 2; ++i) {
            d.raw[i] = SDL_JoystickGetAxis(d.stick, i);
            d.fire[i] = SDL_JoystickGetButton(d.stick, i) != 0;
        }
        unsigned mask = SDL_JoystickNumHats(d.stick) > 0 ? SDL_JoystickGetHat(d.stick, 0) : 0;
        if (SDL_JoystickNumButtons(d.stick) >= 3 && SDL_JoystickGetButton(d.stick, 2)) mask |= 16;
        if (SDL_JoystickNumButtons(d.stick) >= 4 && SDL_JoystickGetButton(d.stick, 3)) mask |= 32;
        return mask;
    }
    auto down = [](SDL_GameControllerButton b) { return SDL_GameControllerGetButton(d.pad, b) != 0; };
    d.raw[0] = SDL_GameControllerGetAxis(d.pad, SDL_CONTROLLER_AXIS_LEFTX);
    d.raw[1] = SDL_GameControllerGetAxis(d.pad, SDL_CONTROLLER_AXIS_LEFTY);
    d.fire[0] = trigger(0, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) || down(SDL_CONTROLLER_BUTTON_A);
    d.fire[1] = trigger(1, SDL_CONTROLLER_AXIS_TRIGGERLEFT) || down(SDL_CONTROLLER_BUTTON_B);
    return (down(SDL_CONTROLLER_BUTTON_DPAD_UP)    ? SDL_HAT_UP : 0)
         | (down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ? SDL_HAT_RIGHT : 0)
         | (down(SDL_CONTROLLER_BUTTON_DPAD_DOWN)  ? SDL_HAT_DOWN : 0)
         | (down(SDL_CONTROLLER_BUTTON_DPAD_LEFT)  ? SDL_HAT_LEFT : 0)
         | (down(SDL_CONTROLLER_BUTTON_START)      ? 16 : 0)
         | (down(SDL_CONTROLLER_BUTTON_BACK)       ? 32 : 0);
}
} // namespace detail

// Single line per SDL index. No numbering, prefixes or trailing blank line.
inline std::string list() {
    std::string result;
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) return result;
    const int n = SDL_NumJoysticks();
    for (int i = 0; i < n; ++i) {
        if (i) result += '\n';
        result += detail::clean(SDL_JoystickNameForIndex(i));
    }
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    return result;
}

inline void keys(void (*send)(int, bool)) {
    if (send == detail::sink) return;
    detail::send(0);
    detail::sink = send;
}

inline void close() {
    detail::detach();
    if (detail::d.enabled) SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    detail::d = {};
}

inline void open(bool enabled, int index, bool assist, int deadzonePercent, bool invertY) {
    controls::close();
    if (!enabled || SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) return;
    auto& d = detail::d;
    d.enabled = true;
    d.index = index;
    d.assist = assist;
    d.invert = invertY;
    const int percent = deadzonePercent < 0 ? 0 : (deadzonePercent > 99 ? 99 : deadzonePercent);
    d.zone = (percent * 32768 + 50) / 100;
    detail::find();
}

inline void event(const SDL_Event& e) {
    auto& d = detail::d;
    if (!d.enabled) return;
    if (e.type == SDL_JOYDEVICEREMOVED && e.jdevice.which == d.id) detail::detach();
    if (e.type == SDL_JOYDEVICEADDED && !d.stick) detail::find();
}

inline void poll(bool focus) {
    auto& d = detail::d;
    if (!d.enabled) return;
    const Uint32 now = SDL_GetTicks();
    SDL_JoystickUpdate();
    if (d.stick && !SDL_JoystickGetAttached(d.stick)) detail::detach();
    if (!d.stick && SDL_TICKS_PASSED(now, d.retry)) detail::find();
    if (!focus || !d.stick) {
        detail::neutral();
        return;
    }
    unsigned mask = detail::sample();
    int x = d.raw[0], y = d.raw[1];
    if (d.assist) fd_steer(&d.filter, now, &x, &y);
    if (fd_mag(x) < d.zone) x = 0;
    if (fd_mag(y) < d.zone) y = 0;
    else if (d.assist) y = fd_pitch(y, d.zone, y < 0 ? 32768 : 32767);
    if (d.invert) y = y == -32768 ? 32767 : -y;
    d.out[0] = static_cast<int16_t>(x);
    d.out[1] = static_cast<int16_t>(y);
    detail::send(mask);
}

inline bool connected() { return detail::d.stick != nullptr; }
inline bool gamepad() { return detail::d.pad != nullptr; }
inline std::string name() { return detail::d.label; }
inline int16_t rawAxis(int i) { return unsigned(i) < 2 ? detail::d.raw[i] : 0; }
inline int16_t axis(int i) { return unsigned(i) < 2 ? detail::d.out[i] : 0; }
inline bool button(int i) { return unsigned(i) < 2 && detail::d.fire[i]; }
} // namespace controls
