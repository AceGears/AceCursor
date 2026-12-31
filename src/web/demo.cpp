// Browser build of the character engine, for the playable demo page.
#include "../core/behavior.h"
#include "../core/effects.h"
#include <memory>
using namespace ace;
static Character C(3); static Effects F; static Surface S; static Pointer P; static Motion M; static DrawStyle D; static std::array<FxCfg, FX_COUNT> X; static float T = 0;
// Canvas wants straight RGBA; the renderer makes premultiplied BGRA.
static const void* rgba(Surface& s) { uint32_t* p = s.pixels(); size_t n = (size_t)s.width() * s.height(); for (size_t i = 0; i < n; i++) { uint32_t v = p[i]; if (!v) continue; uint32_t a = v >> 24, r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255; if (a != 255) { r = r * 255 / a; g = g * 255 / a; b = b * 255 / a; } p[i] = a << 24 | b << 16 | g << 8 | r; } return p; }
#define E(n) extern "C" __attribute__((export_name(#n)))
E(init) void init_() { for (int i = 0; i < FX_COUNT; i++) X[i].color = Color::hex(fxInfo(i).color); X[0].on = true; M.sitAfter = 3; M.lieAfter = 11; M.sleepAfter = 24; }
E(count) int count_() { return (int)allSpecies().size(); }
E(name) const char* name_(int i) { return allSpecies()[(size_t)i].name; }
E(mood) const char* mood_(int i) { return allSpecies()[(size_t)i].personality; }
E(pick) void pick_(int i) { C.setSpecies(i); C.play(Act::Hop); }
E(play) void play_(int a) { C.play((Act)a); }
E(can) int can_(int i, int a) { return Character::supports((Act)a, allSpecies()[(size_t)i]); }
E(act) const char* act_() { return actName(C.act()); }
E(fx) void fx_(int i, int on) { X[(size_t)i].on = on != 0; }
E(move) void move_(float x, float y) { P.pos = {x, y}; }
E(down) void down_(int dbl) { P.left = true; if (dbl) P.doubleClick++; else P.leftDown++; }
E(up) void up_() { P.left = false; }
E(place) void place_(float x, float y) { C.teleport({x, y}); P.pos = {x + 40, y}; }
// Advances one frame and draws it. Returns premultiplied BGRA pixels.
E(frame) const void* frame_(float dt, int w, int h, float dpr, float size) {
    if (S.width() != w || S.height() != h) S.reset(w, h); else S.clear(); M.size = size; M.followDistance = 34 * size; T += dt; C.update(dt, P, M, Mode::Companion); F.update(dt, P.pos, P.leftDown || P.doubleClick, X.data(), 1.2f); P.leftDown = P.doubleClick = 0; auto c = S.canvas(); plutovg_canvas_reset_matrix(c); plutovg_canvas_scale(c, dpr, dpr); F.draw(c, {0, 0}); C.drawAt(c, C.pos(), C.scale(), D); return rgba(S); }
E(thumb) const void* thumb_(int i, int n) { static Surface t; t.reset(n, n); auto& s = allSpecies()[(size_t)i]; Pose p = Character::sample(Act::Sit, .4f, 0, 0, s); drawCharacter(t.canvas(), s, p, .72f, {n * (s.sprite ? .58f : .46f), n * .92f}, s.sprite ? n / 110.f : n / 88.f * (s.ears == Ear::Long ? .82f : 1), D); return rgba(t); }
