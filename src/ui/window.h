#pragma once
#include "studio.h"
#include "ui.h"
namespace ace {
enum class Page { Home, Library, Characters, Studio, Effects, Favorites, Profiles, Settings, Detail, Customize };
class MainWindow {
public:
    explicit MainWindow(App& a) : app(a), demo(5), pick(11), studio(a) {}
    // Draws a full frame. Returns true while something is still animating.
    bool frame(Surface& s, float dpi, const Input& in, float dt); // after a frame: how soon and where the next one is needed
    int nextFps() const { return ui.animating || busy ? 60 : ui.liveFps; } Rect painted;  // logical area changed by the last frame
    bool inputChanged = true;   // the host sets this when anything other than time has changed
    void go(Page p) { page = p; fade = 0; } bool dropFile(const std::string& path); std::string cursorHint() const { return ui.cursorHint; }
    Page page = Page::Home; Ui ui; Studio studio;
    Theme theme() const;
private:
    App& app; Character demo, pick; float fade = 1, themeT = -1; bool busy = true; Page back = Page::Home; std::string cat = "all", search, detail, newCol, colSel, confirmId; int sort = 0, custTab = 0, fxSel = 0, setTab = 0, profSel = 0; bool confirmOpen = false, renaming = false, addApp = false; std::string rename; std::vector<std::string> running; Hotkey* capture = nullptr; Effects padFx; std::string dragId; V2 dragAt; std::map<std::string, Surface> thumbs; bool stageClick = false; int confirmKind = 0;
    void sidebar(); void home(Rect r); void library(Rect r, bool favs); void characters(Rect r); void effects(Rect r); void profiles(Rect r); void settings(Rect r); void detailPage(Rect r); void customize(Rect r);
    void stage(Rect r, Character& c, const Motion& m, float size); void card(const Item& it, Rect r); void preview(const Item& it, Rect r, bool live, float px); float header(Rect r, const std::string& t, const std::string& sub); void thumb(int species, Rect r); bool grade(Grade& g, float x, float& y, float w, const std::string& id); void importDialog(); void exportDialog(const std::string& id); std::string hotkeyText(const Hotkey& h) const;
};
}  // namespace ace
