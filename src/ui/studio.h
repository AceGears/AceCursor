#pragma once
#include "ui.h"
namespace ace {
// Pixel editor: a stack of layers per frame, with a timeline.
struct Layer { Image img; std::string name; float opacity = 1; bool visible = true; };
struct DocFrame { std::vector<Layer> layers; int ms = 100; };
struct Doc { int w = 32, h = 32, hotX = 0, hotY = 0; std::vector<DocFrame> frames; std::string name = "My cursor", id; bool loop = true; };
Image flatten(const DocFrame& f, int w, int h);
// Pure editing operations, shared with the tests.
namespace edit {
void line(Image& i, int x0, int y0, int x1, int y1, int size, const uint8_t rgba[4], bool round);
void fill(Image& i, int x, int y, const uint8_t rgba[4], int tolerance);
void removeBackground(Image& i, int tolerance);
void flip(Image& i, bool horizontal); void rotate90(Image& i); void outline(Image& i, const uint8_t rgba[4]); void shadow(Image& i, int dx, int dy, float strength); Rect content(const Image& i);
}
class Studio {
public:
    explicit Studio(App& a); void draw(Ui& ui, Rect r, float& headerY); void open(const std::string& id); void openAnim(const Anim& a, const std::string& name); void newDoc(int size); Doc doc;
private:
    App& app; int tool = 0, brush = 1, cur = 0, lay = 0; Color ink = Color::hex(0xFF9A3D); std::vector<Doc> undo_, redo_; float zoom = 0, playT = 0, tol = .12f; bool onion = false, playing = false, grid = true, slicing = false, testing = false; V2 last_{-1, -1}; int cols = 4, rows = 1; std::string msg_; Image sheet_; int resize_ = 32; int tab = 0; std::string dims_; Surface buf_;
    void push(); Image& img() { return doc.frames[cur].layers[lay].img; } void eachLayer(const std::function<void(Image&)>& f); void fix(); Anim anim() const; void save(bool use); void exportAs(); void import();
};
}  // namespace ace
