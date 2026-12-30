// Procedurally drawn cursor sets: each style draws all 17 system roles at any size.
#pragma once
#include "codec.h"
namespace ace {
enum class Family { Classic, Rounded, Slim, Sharp, Pixel, Paw, Wand, Leaf, Dot, Crystal };
enum class Fx { None, Pulse, Hue, Sparkle, Run, Flicker, Bob, Glitch };
struct CursorStyle { const char* id; const char* name; Family family; Color fill, fill2, line, accent; Fx fx; float glow; float lineW; std::vector<const char*> cats; };
const std::vector<CursorStyle>& cursorStyles();
int styleIndex(const std::string& id);
struct CursorLook {              // user customisation applied on top of a style
    float size = 32, opacity = 1, outline = 1, shadow = .35f, glow = 1, speed = 1, intensity = 1;
    Grade grade; bool customFill = false, gradient = false, customLine = false; Color fill{1, 1, 1}, fill2{.6f, .8f, 1}, line{0, 0, 0};
    float hotX = 0, hotY = 0;    // nudge, in 32nds of the cursor
    bool animate = true;
};
constexpr float LOOP_SECONDS = 1.6f;
// Hotspot in 0..1 of the image.
V2 hotspot(Family f, Role r);
void drawCursor(plutovg_canvas_t* c, const CursorStyle& s, const CursorLook& k, Role r, float t, V2 topLeft, float px, bool hover = false, float press = 0);
bool isAnimated(const CursorStyle& s, const CursorLook& k, Role r);
Anim renderRole(const CursorStyle& s, const CursorLook& k, Role r, int px, int fps = 20);
}  // namespace ace
