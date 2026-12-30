#pragma once
#include "behavior.h"
#include "cursors.h"
#include "effects.h"
#include <nlohmann/json.hpp>
namespace ace {
struct Sound { bool on = false; float master = .6f, voice = .8f, purr = .7f, taps = .6f, click = .5f, frequency = .5f; };
struct Look {                       // everything a profile stores
    Mode mode = Mode::Companion;
    std::string cursor = "marmalade", character = "orange-tabby";
    bool replaceCursor = false;     // also use the chosen cursor set while a companion is out
    CursorLook look; Motion motion; DrawStyle body; bool effects = true; std::array<FxCfg, FX_COUNT> fx; Sound sound;
    int fps = 60; Look();
};
struct Profile { std::string name = "General Desktop"; std::vector<std::string> apps; Look look; };
struct Hotkey { int mods = 0, key = 0; };  // mods: 1 ctrl, 2 alt/option, 4 shift, 8 win/cmd
struct Settings {
    std::vector<Profile> profiles{Profile{}}; int active = 0;
    bool enabled = true, autostart = false, startHidden = false, autoSwitch = true, pauseFullscreen = true, batterySaver = true, listView = false, seenIntro = false, translucent = false;
    int theme = 0; Color accent = Color::hex(0xFF9A3D); float thumb = 1;
    std::vector<std::string> excluded, favorites, recents; std::map<std::string, std::vector<std::string>> collections;
    Hotkey keyToggle{3, 'C'}, keyRestore{7, 'R'}, keyPause{3, 'P'}, keyNext{3, 'N'};
    Look& look() { return profiles[active].look; } const Look& look() const { return profiles[active].look; }
};
nlohmann::json toJson(const Settings& s); void fromJson(const nlohmann::json& j, Settings& s);
nlohmann::json lookToJson(const Look& l); void lookFromJson(const nlohmann::json& j, Look& l);
}  // namespace ace
