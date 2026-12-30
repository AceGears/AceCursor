// Small immediate-mode toolkit drawn entirely with plutovg. Coordinates are logical pixels.
#pragma once
#include "../core/app.h"
namespace ace {
enum Key { K_BACK = 1, K_ENTER, K_ESC, K_TAB, K_LEFT, K_RIGHT, K_UP, K_DOWN, K_DEL, K_HOME, K_END };
struct Input {
    V2 mouse{-1, -1}; bool down = false, pressed = false, released = false, dbl = false, right = false; float wheel = 0; std::string text;
    struct KeyEv { int key; bool ctrl, shift; int ch; int mods; }; std::vector<KeyEv> keys;   // ch: upper-case letter/digit for shortcuts
};
struct Rect { float x = 0, y = 0, w = 0, h = 0; bool has(V2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } Rect inset(float a) const { return {x + a, y + a, w - 2 * a, h - 2 * a}; } float r() const { return x + w; } float b() const { return y + h; } V2 c() const { return {x + w / 2, y + h / 2}; } };
struct Theme { Color bg, side, panel, raised, line, text, muted, accent, onAccent, stage0, stage1; bool dark; };
enum class Ico { Home, Grid, Cat, Brush, Spark, Heart, HeartFill, Layers, Gear, Search, Close, Plus, Trash, Copy, Undo, Redo, Play, Pause, Left, Right, Import, Export, Eraser, Fill, Drop, Target, Eye, EyeOff, List, Check, Flip, Rotate, Power, Restore, Sliders, Hand, Pencil };
enum class Al { L, C, R };

class Ui {
public:
    Ui(); ~Ui();
    void begin(Surface& s, float dpi, const Input& in, float dt, const Theme& t); void end();
    plutovg_canvas_t* cv = nullptr; Theme th; Input in; float W = 0, H = 0, dt = 0, time = 0; bool animating = false; Rect liveArea; int liveFps = 0;  // animating = whole window; live = just this area, at this rate
    void live(Rect r, int fps) { if (!clips_.empty()) { const Rect& c = clips_.back(); float x = std::max(c.x, r.x), y = std::max(c.y, r.y); r = {x, y, std::min(c.r(), r.r()) - x, std::min(c.b(), r.b()) - y}; } if (r.w <= 0 || r.h <= 0) return; if (liveFps) { float x = std::min(liveArea.x, r.x), y = std::min(liveArea.y, r.y); r = {x, y, std::max(liveArea.r(), r.r()) - x, std::max(liveArea.b(), r.b()) - y}; } liveArea = r; liveFps = std::max(liveFps, fps); }
    std::string cursorHint;  // "link", "text", ""
    // drawing
    void rect(Rect r, Color c, float rad = 0); void stroke(Rect r, Color c, float w = 1, float rad = 0); void shadow(Rect r, float rad, float k = 1); void icon(Ico i, V2 c, float s, Color k, float w = 1.7f);
    float text(const std::string& s, float x, float y, float size, Color c, int font = 0, Al al = Al::L, float maxW = 1e9f);   // font 0 body, 1 bold, 2 display; y = baseline
    float textW(const std::string& s, float size, int font = 0); float para(const std::string& s, Rect r, float size, Color c, float lh = 1.45f, int font = 0);  // returns height
    void clip(Rect r); void unclip();
    // interaction
    float anim(const std::string& id, float target, float rate = 14); bool hover(Rect r) const; bool click(const std::string& id, Rect r); bool focused(const std::string& id) const { return focus_ == id; } bool focusRing(const std::string& id, Rect r, float rad);
    // widgets
    bool button(const std::string& id, const std::string& label, Rect r, bool primary = false, int ic = -1, bool enabled = true); bool iconBtn(const std::string& id, Ico i, V2 c, const std::string& tip, float s = 32, bool on = false, bool enabled = true); bool toggle(const std::string& id, const std::string& label, bool& v, Rect r, const std::string& note = {}); bool slider(const std::string& id, const std::string& label, float& v, float lo, float hi, Rect r, const std::function<std::string(float)>& fmt = {}); bool segmented(const std::string& id, const std::vector<std::string>& o, int& v, Rect r); bool chip(const std::string& id, const std::string& label, bool on, float& x, float& y, float right, float left); bool field(const std::string& id, std::string& v, Rect r, const std::string& hint, int ic = -1); bool swatch(const std::string& id, const std::string& label, Color& c, Rect r);
    // scroll area: returns y offset to add to content; call endScroll with the content height
    float beginScroll(const std::string& id, Rect r); void endScroll(const std::string& id, Rect r, float content);
    void tooltip(const std::string& t, Rect at); void openPicker(Color* c); bool pickerOpen() const { return pick_; } bool drawPicker();  // true while the colour changes
    bool blocked = false;       // a modal owns input
    bool confirm(const std::string& title, const std::string& body, const std::string& yes, bool& open);
    std::string hot;            // slider / canvas currently dragged
    void setFocus(const std::string& f) { focus_ = f; }
    V2 clipOff{};
private:
    plutovg_font_face_t* face_[3]; std::map<std::string, float> an_; std::map<std::string, float> scroll_; std::map<std::string, float> scrollT_; std::string focus_, tip_; Rect tipAt_; float tipT_ = 0; std::string tipWas_; std::vector<std::string> order_; std::vector<Rect> clips_; bool ring_ = false; size_t caret_ = 0; Color* pick_ = nullptr; float ph_ = 0, ps_ = 0, pv_ = 0; std::string hexEdit_; int tabDir_ = 0;
};
}  // namespace ace
