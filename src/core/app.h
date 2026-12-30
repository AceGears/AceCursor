// The application, independent of any operating system. Platform layers implement Host.
#pragma once
#include "audio.h"
#include "settings.h"
#include <functional>
namespace ace {
struct RoleFile { Role role; Anim art; };
struct FileFilter { std::string name, patterns; };  // patterns: "*.png;*.gif"
class Host {
public:
    virtual ~Host() = default;
    virtual bool systemCursorsSupported() const = 0;
    virtual std::string systemCursorNote() const = 0;                       // plain-language limits on this OS
    virtual int applySystemCursors(const std::vector<RoleFile>& roles) = 0;  // returns how many roles were set
    virtual void restoreSystemCursors() = 0;
    virtual void playWav(const Bytes& wav) = 0;
    virtual std::string openFile(const std::vector<FileFilter>& f) = 0;     // empty = cancelled
    virtual std::vector<std::string> openFiles(const std::vector<FileFilter>& f) = 0;
    virtual std::string saveFile(const std::string& suggested, const std::vector<FileFilter>& f) = 0;
    virtual std::vector<std::string> runningApps() = 0;
    virtual bool setAutostart(bool on) = 0;
    virtual void hotkeysChanged() {}
    virtual bool systemDark() const { return true; }
    virtual std::string dataDir() const = 0;
};
struct Item { std::string id, name; enum Kind { StaticC, AnimatedC, CharacterC, CustomC } kind; std::vector<std::string> cats; int index = -1; };
struct Metrics { float cpu = -1, memMb = -1, frameMs = 0; int fps = 0; };  // measured; negative = not measured yet
struct OverlayBox { bool visible = false; int x = 0, y = 0, w = 0, h = 0; };

class App {
public:
    explicit App(Host& h);
    ~App();
    Host& host; Settings s; Metrics metrics; Character pet; Effects fx;
    std::map<std::string, CursorPack> customs; bool paused = false, safeMode = false, stageHover = false, suspended = false, onBattery = false; std::string suspendedWhy, activeApp, toast; float toastAge = 99;

    void load(); void save(); void saveSoon() { dirtyIn_ = .6f; }
    // Per frame. dpi: overlay scale of the monitor the pointer is on. Returns true when the overlay needs redrawing.
    bool tick(float dt, const Pointer& p, float dpi);
    int wantedFps() const;
    OverlayBox petBox() const, fxBox() const;
    // Where the pointer image can't be replaced (macOS), the chosen artwork rides beside the pointer instead.
    OverlayBox charmBox() const; void drawCharm(plutovg_canvas_t* c) const;
    void drawPet(plutovg_canvas_t* c, const OverlayBox& b) const, drawFx(plutovg_canvas_t* c, const OverlayBox& b) const;
    bool petVisible() const; bool live() const { return s.enabled && !suspended && !excluded_ && !safeMode; }

    void refresh();                                 // re-render and apply cursors now
    void refreshSoon() { applyIn_ = .18f; saveSoon(); }  // debounced, for sliders
    void setEnabled(bool on); void restoreDefaults(); void setMode(Mode m); void useItem(const std::string& id); void previous(); void nextCharacter(); void setProfile(int i);
    void foregroundApp(const std::string& name); void setSuspended(bool on, const std::string& why = {});
    bool favorite(const std::string& id) const; void toggleFavorite(const std::string& id);
    void say(const std::string& t) { toast = t; toastAge = 0; }
    void cue(const std::string& c, bool force = false);

    const std::vector<Item>& items(); void itemsChanged() { items_.clear(); } const Item* item(const std::string& id);
    std::string addCustom(const CursorPack& p, const std::string& replaceId = {}); bool removeCustom(const std::string& id); bool importFile(const std::string& path, std::string& err, std::string* id = nullptr); bool importBytes(const Bytes& b, const std::string& name, std::string& err, std::string* id = nullptr);
    CursorPack packFor(const std::string& id, int px);  // any library cursor as an exportable pack
    std::vector<RoleFile> rolesFor(const Look& l, int px); int lastApplied = 0; int cursorPx = 32;
private:
    V2 ptr_; float clock_ = 0; bool charm() const; std::vector<Item> items_; float dirtyIn_ = -1, applyIn_ = -1, dpi_ = 1, cueWait_ = 0; bool excluded_ = false, applied_ = false; std::vector<std::string> history_; std::mt19937 rng_{99}; uint32_t cueSeed_ = 1;
};
}  // namespace ace
