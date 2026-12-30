#include "cursors.h"
namespace ace {
static Color H(uint32_t v) { return Color::hex(v); }
static float lum601(Color c) { return .3f * c.r + .59f * c.g + .11f * c.b; }
const std::vector<CursorStyle>& cursorStyles() {
    using F = Family; static const std::vector<CursorStyle> v = {
        {"ink", "Ink", F::Classic, H(0x1B1E2A), H(0x2C3042), H(0xFFFFFF), H(0xFF9A3D), Fx::None, 0, 1.6f, {"static", "minimalist"}},
        {"paper", "Paper", F::Classic, H(0xFFFFFF), H(0xEDEFF5), H(0x1B1E2A), H(0x3D7BFF), Fx::None, 0, 1.6f, {"static", "minimalist"}},
        {"pebble", "Pebble", F::Rounded, H(0xF4F1EA), H(0xCFC9BD), H(0x3B3A40), H(0x5C8D89), Fx::None, 0, 1.7f, {"static", "minimalist"}},
        {"hairline", "Hairline", F::Slim, H(0xFFFFFF), H(0xFFFFFF), H(0x20232E), H(0x20232E), Fx::None, 0, 1.2f, {"static", "minimalist"}},
        {"marmalade", "Marmalade", F::Rounded, H(0xFFB15C), H(0xF07F2E), H(0x4A2A17), H(0xFFF1DC), Fx::None, 0, 1.8f, {"static"}},
        {"mint", "Mint", F::Rounded, H(0xB9F5DC), H(0x4FCBA0), H(0x12473A), H(0xFFFFFF), Fx::None, 0, 1.7f, {"static"}},
        {"dot", "Precision Dot", F::Dot, H(0xFF4D5E), H(0xD92B45), H(0xFFFFFF), H(0xFF4D5E), Fx::None, 0, 1.8f, {"static", "minimalist"}},
        {"high-contrast", "High Contrast", F::Classic, H(0xFFE600), H(0xFFE600), H(0x000000), H(0x000000), Fx::None, 0, 2.6f, {"static"}},
        {"strike", "Strike", F::Sharp, H(0xFF3B46), H(0x9C1020), H(0x14090B), H(0xFFD7A8), Fx::None, 0, 1.6f, {"static", "gaming"}},
        {"vanguard", "Vanguard", F::Sharp, H(0x9FB8C9), H(0x3E566B), H(0x0E161E), H(0x59E0FF), Fx::Run, .3f, 1.6f, {"animated", "gaming"}},
        {"arcade", "Arcade", F::Pixel, H(0xFFFFFF), H(0xFFFFFF), H(0x15131E), H(0xFF4F9A), Fx::None, 0, 2.2f, {"static", "pixel", "gaming"}},
        {"cartridge", "Cartridge", F::Pixel, H(0x8BE04E), H(0x3FA33C), H(0x15270F), H(0xF6FF9E), Fx::Pulse, 0, 2.2f, {"animated", "pixel", "gaming"}},
        {"potion", "Potion", F::Pixel, H(0xC58BFF), H(0x7A3BE0), H(0x1D0F33), H(0x7CF4FF), Fx::Bob, 0, 2.2f, {"animated", "pixel", "fantasy"}},
        {"paw-ginger", "Ginger Paw", F::Paw, H(0xF7B264), H(0xE8893A), H(0x4A2A17), H(0xFFD3C4), Fx::None, 0, 1.7f, {"static", "animals"}},
        {"paw-midnight", "Midnight Paw", F::Paw, H(0x4A4757), H(0x2A2833), H(0xF4F2F8), H(0xF3A6B8), Fx::None, 0, 1.6f, {"static", "animals"}},
        {"paw-snow", "Snow Paw", F::Paw, H(0xFFFFFF), H(0xE4E0E6), H(0x4B4450), H(0xF7A9B5), Fx::Bob, 0, 1.6f, {"animated", "animals"}},
        {"starling-wand", "Starling Wand", F::Wand, H(0xFFD966), H(0xFF9EC4), H(0x5B2A5E), H(0xFFFFFF), Fx::Sparkle, .6f, 1.5f, {"animated", "fantasy", "anime"}},
        {"moon-wand", "Moon Wand", F::Wand, H(0xCFE3FF), H(0x8FA2FF), H(0x232A63), H(0xFFF6C9), Fx::Sparkle, .7f, 1.5f, {"animated", "fantasy", "anime"}},
        {"sakura", "Sakura", F::Rounded, H(0xFFE3EC), H(0xFF9DBB), H(0x7B2E4B), H(0xFFFFFF), Fx::Sparkle, .2f, 1.6f, {"animated", "anime", "nature", "seasonal"}},
        {"shonen", "Shonen Spark", F::Sharp, H(0xFFE24D), H(0xFF8A1E), H(0x3A1604), H(0xFFFFFF), Fx::Flicker, .7f, 1.7f, {"animated", "anime"}},
        {"amethyst", "Amethyst", F::Crystal, H(0xE7C6FF), H(0x8C45E8), H(0x2C0E52), H(0xFFFFFF), Fx::Sparkle, .4f, 1.4f, {"animated", "fantasy"}},
        {"glacier", "Glacier", F::Crystal, H(0xE6FBFF), H(0x5FB7E8), H(0x0F3A57), H(0xFFFFFF), Fx::None, .2f, 1.4f, {"static", "fantasy", "seasonal"}},
        {"grid-runner", "Grid Runner", F::Sharp, H(0x10142B), H(0x1D1440), H(0x22E9FF), H(0xFF2FA8), Fx::Run, .9f, 1.5f, {"animated", "cyberpunk", "neon"}},
        {"netglitch", "Netglitch", F::Sharp, H(0xFCEE21), H(0xFFB800), H(0x0B0B12), H(0x00F0FF), Fx::Glitch, .3f, 1.6f, {"animated", "cyberpunk"}},
        {"chrome-rain", "Chrome Rain", F::Classic, H(0xC9D6E8), H(0x5A6B8C), H(0x0B1020), H(0x44F1C2), Fx::Run, .5f, 1.5f, {"animated", "cyberpunk"}},
        {"neon-pink", "Neon Pink", F::Slim, H(0x1A0A18), H(0x1A0A18), H(0xFF4FC3), H(0xFFD0F0), Fx::Pulse, 1.2f, 1.7f, {"animated", "neon"}},
        {"neon-lime", "Neon Lime", F::Rounded, H(0x0B160A), H(0x0B160A), H(0x9DFF3C), H(0xEBFFD0), Fx::Pulse, 1.2f, 1.7f, {"animated", "neon"}},
        {"spectrum", "Spectrum", F::Rounded, H(0xFF5A6E), H(0x6C5CFF), H(0xFFFFFF), H(0xFFFFFF), Fx::Hue, .5f, 1.6f, {"animated", "neon"}},
        {"fern", "Fern", F::Leaf, H(0xA5DB6B), H(0x3F9142), H(0x173A1C), H(0xE9FFC9), Fx::Bob, 0, 1.5f, {"animated", "nature"}},
        {"maple", "Maple", F::Leaf, H(0xFFB547), H(0xD8432B), H(0x4F150C), H(0xFFE8C2), Fx::Bob, 0, 1.5f, {"animated", "nature", "seasonal"}},
        {"frostbite", "Frostbite", F::Crystal, H(0xFFFFFF), H(0xA9DCF7), H(0x24577A), H(0xFFFFFF), Fx::Sparkle, .5f, 1.4f, {"animated", "seasonal"}},
        {"ember", "Ember", F::Classic, H(0xFFD15A), H(0xF0421C), H(0x3B0D05), H(0xFFF3C2), Fx::Flicker, .8f, 1.6f, {"animated", "fantasy", "seasonal"}},
        {"lagoon", "Lagoon", F::Rounded, H(0x8BF0F0), H(0x2877D9), H(0x0A2A57), H(0xFFFFFF), Fx::Pulse, .4f, 1.6f, {"animated", "nature"}},
    }; return v;
}
int styleIndex(const std::string& id) { auto& v = cursorStyles(); for (size_t i = 0; i < v.size(); i++) if (id == v[i].id) return (int)i; return -1; }
static V2 hot32(Family f, Role r) {
    switch (r) { case Role::Normal: case Role::Working: case Role::Help: case Role::Location: case Role::Person: return f == Family::Paw ? V2{10, 3} : f == Family::Dot && r == Role::Normal ? V2{16, 16} : f == Family::Wand ? V2{8, 8} : V2{4, 3}; case Role::Link: return f == Family::Paw ? V2{10, 3} : V2{12, 3}; case Role::Pen: return {4, 28}; case Role::Alternate: return {16, 3}; default: return {16, 16}; }
}
V2 hotspot(Family f, Role r) { return hot32(f, r) * (1 / 32.f); }
namespace {
struct Pen { plutovg_path_t* p = plutovg_path_create(); ~Pen() { plutovg_path_destroy(p); } void poly(std::initializer_list<V2> v) { bool f = true; for (V2 q : v) { if (f) plutovg_path_move_to(p, q.x, q.y); else plutovg_path_line_to(p, q.x, q.y); f = false; } plutovg_path_close(p); } void round(std::initializer_list<V2> in, float r) { std::vector<V2> v(in); int n = (int)v.size(); for (int i = 0; i < n; i++) { V2 a = v[(i + n - 1) % n], b = v[i], c = v[(i + 1) % n]; V2 u = a - b, w = c - b; float lu = len(u), lw = len(w), k = std::min({r, lu * .45f, lw * .45f}); V2 s = b + u * (k / lu), e = b + w * (k / lw); if (i) plutovg_path_line_to(p, s.x, s.y); else plutovg_path_move_to(p, s.x, s.y); plutovg_path_quad_to(p, b.x, b.y, e.x, e.y); } plutovg_path_close(p); } void circle(V2 c, float r) { plutovg_path_add_circle(p, c.x, c.y, r); } void ell(V2 c, float a, float b) { plutovg_path_add_ellipse(p, c.x, c.y, a, b); } void rect(float x, float y, float w, float h, float r) { plutovg_path_add_round_rect(p, x, y, w, h, r, r); } };
void star(Pen& q, V2 c, float R, float r, int n, float rot) { for (int i = 0; i < n * 2; i++) { float a = rot + i * PI / n - PI / 2, k = i % 2 ? r : R; float x = c.x + cosf(a) * k, y = c.y + sinf(a) * k; if (i) plutovg_path_line_to(q.p, x, y); else plutovg_path_move_to(q.p, x, y); } plutovg_path_close(q.p); }
void arrow(Pen& q, Family f) {
    switch (f) {
        case Family::Rounded: q.round({{4, 3}, {24.5f, 15.5f}, {15.2f, 17.6f}, {10.6f, 26.4f}}, 3.2f); break;
        case Family::Slim: q.round({{4, 3}, {20, 19}, {12.4f, 19.4f}, {8, 25.6f}}, .6f); break;
        case Family::Sharp: q.poly({{4, 3}, {25, 13}, {16.4f, 15.6f}, {22.5f, 23.5f}, {19, 26}, {13.2f, 18}, {9, 26}}); break;
        case Family::Crystal: q.poly({{4, 3}, {18, 7.5f}, {23, 20}, {16, 25.5f}, {7, 17.5f}}); break;
        case Family::Leaf: plutovg_path_move_to(q.p, 4, 3); plutovg_path_cubic_to(q.p, 17, 2, 25, 9, 22, 23); plutovg_path_cubic_to(q.p, 9, 25, 3, 16, 4, 3); plutovg_path_close(q.p); break;
        case Family::Dot: q.circle({16, 16}, 5); break;
        case Family::Paw: q.round({{10, 3}, {15.6f, 5}, {17, 12}, {24.5f, 15}, {25.5f, 23}, {21, 29}, {11.5f, 29}, {7, 23}, {5, 6}}, 4.5f); break;
        case Family::Wand: q.round({{12, 13.6f}, {14.4f, 11.4f}, {28, 26.5f}, {25.6f, 28.8f}}, 1.2f); star(q, {9.5f, 9.5f}, 7.6f, 3.5f, 5, -.35f); break;
        default: q.round({{4, 3}, {4, 25}, {9.6f, 19.8f}, {13.4f, 28}, {17.4f, 26.2f}, {13.7f, 18.2f}, {21.2f, 17.8f}}, .5f);
    }
}
void hand(Pen& q, Family f) { if (f == Family::Paw) { arrow(q, f); return; } float r = f == Family::Sharp || f == Family::Pixel ? .7f : 2.f; q.round({{10.2f, 3}, {13.8f, 3}, {14.2f, 12}, {24.5f, 14}, {25.2f, 22}, {22, 29}, {12.5f, 29}, {5, 19.5f}, {7.4f, 17}, {10, 19}}, r); }
void doubleArrow(Pen& q, float ang) { V2 v[] = {{16, 4}, {21.5f, 10}, {17.8f, 10}, {17.8f, 22}, {21.5f, 22}, {16, 28}, {10.5f, 22}, {14.2f, 22}, {14.2f, 10}, {10.5f, 10}}; float c = cosf(ang), s = sinf(ang); for (int i = 0; i < 10; i++) { V2 d = v[i] - V2{16, 16}; V2 p{16 + d.x * c - d.y * s, 16 + d.x * s + d.y * c}; if (i) plutovg_path_line_to(q.p, p.x, p.y); else plutovg_path_move_to(q.p, p.x, p.y); } plutovg_path_close(q.p); }
}  // namespace
bool isAnimated(const CursorStyle& s, const CursorLook& k, Role r) { return k.animate && (s.fx != Fx::None || r == Role::Busy || r == Role::Working); }

static void paintVector(plutovg_canvas_t* c, const CursorStyle& s, const CursorLook& k, Role r, float t, float px, bool hover, float press) {
    float u = px / 32, ph = fmodf(t / LOOP_SECONDS, 1.f), w = sinf(ph * 2 * PI), I = k.intensity; bool an = k.animate;
    Fx fx = an ? s.fx : Fx::None; Color f1 = k.customFill ? k.fill : apply(k.grade, s.fill), f2 = k.customFill ? (k.gradient ? k.fill2 : mix(k.fill, {0, 0, 0}, .18f)) : apply(k.grade, s.fill2), ln = k.customLine ? k.line : apply(k.grade, s.line), ac = apply(k.grade, s.accent);
    if (fx == Fx::Hue) { auto sh = [&](Color q) { float h, S, v; toHsv(q, h, S, v); return fromHsv(h + ph, S, v, q.a); }; f1 = sh(f1); f2 = sh(f2); }
    plutovg_canvas_save(c); plutovg_canvas_scale(c, u, u); V2 hs = hot32(s.family, r); float z = 1 + (hover ? .05f : 0) - press * .10f * I; if (fx == Fx::Flicker) z += w * .015f * I;
    plutovg_canvas_translate(c, hs.x, hs.y); plutovg_canvas_scale(c, z, z); if (fx == Fx::Bob) plutovg_canvas_rotate(c, w * .07f * I); plutovg_canvas_translate(c, -hs.x, -hs.y);
    Pen q; bool ring = false;
    switch (r) {
        case Role::Normal: case Role::Help: case Role::Working: case Role::Location: case Role::Person: arrow(q, s.family); break; case Role::Link: hand(q, s.family); break;
        case Role::Precision: q.rect(15, 3, 2, 10, .8f); q.rect(15, 19, 2, 10, .8f); q.rect(3, 15, 10, 2, .8f); q.rect(19, 15, 10, 2, .8f); q.circle({16, 16}, 1.1f); break;
        case Role::Text: q.round({{11, 4}, {21, 4}, {21, 6.4f}, {17.2f, 6.4f}, {17.2f, 25.6f}, {21, 25.6f}, {21, 28}, {11, 28}, {11, 25.6f}, {14.8f, 25.6f}, {14.8f, 6.4f}, {11, 6.4f}}, .8f); break;
        case Role::Pen: q.round({{4, 28}, {6, 21}, {21, 6}, {26, 11}, {11, 26}}, 1.2f); break; case Role::SizeNS: doubleArrow(q, 0); break; case Role::SizeWE: doubleArrow(q, PI / 2); break; case Role::SizeNWSE: doubleArrow(q, -PI / 4); break; case Role::SizeNESW: doubleArrow(q, PI / 4); break;
        case Role::Move: q.round({{16, 3}, {20.5f, 8}, {17.5f, 8}, {17.5f, 14.5f}, {24, 14.5f}, {24, 11.5f}, {29, 16}, {24, 20.5f}, {24, 17.5f}, {17.5f, 17.5f}, {17.5f, 24}, {20.5f, 24}, {16, 29}, {11.5f, 24}, {14.5f, 24}, {14.5f, 17.5f}, {8, 17.5f}, {8, 20.5f}, {3, 16}, {8, 11.5f}, {8, 14.5f}, {14.5f, 14.5f}, {14.5f, 8}, {11.5f, 8}}, .5f); break;
        case Role::Alternate: q.round({{16, 3}, {24, 13}, {18.4f, 13}, {18.4f, 28}, {13.6f, 28}, {13.6f, 13}, {8, 13}}, 1); break; case Role::Busy: case Role::Unavailable: ring = true; break; default: break;
    }
    float lw = s.lineW * k.outline * 2; plutovg_canvas_set_line_join(c, PLUTOVG_LINE_JOIN_ROUND); plutovg_canvas_set_line_cap(c, PLUTOVG_LINE_CAP_ROUND);
    auto paint = [&](plutovg_path_t* p, bool filled = true) {
        if (k.shadow > 0) { plutovg_canvas_save(c); plutovg_canvas_translate(c, .7f, 1.3f); for (int i = 3; i > 0; i--) { setColor(c, {0, 0, 0, .12f * k.shadow}); plutovg_canvas_set_line_width(c, lw + i * 1.3f); plutovg_canvas_stroke_path(c, p); } plutovg_canvas_restore(c); }
        float g = s.glow * k.glow * (fx == Fx::Pulse ? 1 + w * .55f * I : fx == Fx::Flicker ? 1 + (w + sinf(ph * 6 * PI) * .5f) * .35f * I : 1); if (g > .02f) { Color gc = lum601(ln) > .35f ? ln : f1; for (int i = 4; i > 0; i--) { setColor(c, gc.alpha(clampf(.09f * g, 0, .3f))); plutovg_canvas_set_line_width(c, lw + i * 1.7f); plutovg_canvas_stroke_path(c, p); } }
        if (fx == Fx::Glitch) { float o = (fmodf(ph * 5, 1) < .28f ? 1.7f : .55f) * I; for (int i = -1; i <= 1; i += 2) { plutovg_canvas_save(c); plutovg_canvas_translate(c, o * i, 0); setColor(c, (i < 0 ? ac : H(0xFF2FA8)).alpha(.8f)); plutovg_canvas_set_line_width(c, lw); plutovg_canvas_stroke_path(c, p); plutovg_canvas_fill_path(c, p); plutovg_canvas_restore(c); } }
        if (lw > .05f) { setColor(c, ln); plutovg_canvas_set_line_width(c, lw); plutovg_canvas_stroke_path(c, p); }
        if (fx == Fx::Run) { float L = plutovg_path_length(p); float d[2] = {L * .22f, L * .78f}; plutovg_canvas_save(c); plutovg_canvas_set_dash(c, -ph * L, d, 2); setColor(c, ac); plutovg_canvas_set_line_width(c, lw * .85f); plutovg_canvas_stroke_path(c, p); plutovg_canvas_restore(c); }
        if (filled) { Color a = f1, b = f2; if (fx == Fx::Pulse) a = mix(f1, ac, (.5f + .5f * w) * .35f * I); setLinear(c, {6, 3}, {20, 27}, a, b); plutovg_canvas_fill_path(c, p); }
    };
    if (ring) { Pen o; if (r == Role::Unavailable) { o.circle({16, 16}, 11); o.circle({16, 16}, 7.4f); Pen bar; bar.poly({{9.2f, 11.6f}, {11.6f, 9.2f}, {22.8f, 20.4f}, {20.4f, 22.8f}}); plutovg_canvas_set_fill_rule(c, PLUTOVG_FILL_RULE_EVEN_ODD); paint(o.p); plutovg_canvas_set_fill_rule(c, PLUTOVG_FILL_RULE_NON_ZERO); paint(bar.p); }
        else { float a = an ? ph * 2 * PI : 0; setColor(c, ln); plutovg_canvas_set_line_width(c, 4 + lw); plutovg_canvas_circle(c, 16, 16, 9.5f); plutovg_canvas_stroke(c); setColor(c, mix(f1, ln, .55f)); plutovg_canvas_set_line_width(c, 3.6f); plutovg_canvas_circle(c, 16, 16, 9.5f); plutovg_canvas_stroke(c); setColor(c, lum601(f1) > .2f ? f1 : ac); plutovg_canvas_arc(c, 16, 16, 9.5f, a, a + PI * (.75f + .35f * w), false); plutovg_canvas_stroke(c); } }
    else { paint(q.p);
        if (s.family == Family::Paw && (r != Role::Pen && hs.x == 10)) { Pen t2; t2.ell({9.6f, 7.4f}, 2.1f, 2.6f); t2.ell({17.5f, 21.8f}, 4.6f, 3.6f); t2.ell({12, 16.4f}, 1.7f, 2.1f); t2.ell({16.8f, 15.4f}, 1.7f, 2.1f); t2.ell({21.4f, 17.2f}, 1.6f, 2.f); setColor(c, ac); plutovg_canvas_fill_path(c, t2.p); }
        if (s.family == Family::Crystal && r != Role::Text) { V2 e = r == Role::Normal || r == Role::Help || r == Role::Working ? V2{12, 13} : V2{16, 16}; plutovg_canvas_save(c); plutovg_canvas_clip_path(c, q.p); setColor(c, {1, 1, 1, .38f}); Pen a; a.poly({{4, 3}, e, {7, 17.5f}}); plutovg_canvas_fill_path(c, a.p); setColor(c, {0, 0, 0, .13f}); Pen b; b.poly({e, {23, 20}, {16, 25.5f}}); plutovg_canvas_fill_path(c, b.p); plutovg_canvas_restore(c); }
        if (s.family == Family::Leaf && hs.x == 4 && r != Role::Pen) { setColor(c, ln.alpha(.6f)); plutovg_canvas_set_line_width(c, 1); plutovg_canvas_move_to(c, 6, 5); plutovg_canvas_quad_to(c, 13, 10, 21, 22); plutovg_canvas_stroke(c); for (int i = 0; i < 3; i++) { float x = 9.5f + i * 4, y = 8 + i * 4.6f; plutovg_canvas_move_to(c, x, y); plutovg_canvas_line_to(c, x + 4, y - 1); plutovg_canvas_move_to(c, x, y); plutovg_canvas_line_to(c, x - 1, y + 4); plutovg_canvas_stroke(c); } }
        if (r == Role::Help || r == Role::Location || r == Role::Person || r == Role::Working) { V2 o{24, 23}; Color bl = lum601(f1) > .25f || k.customFill ? f1 : ac;
            if (r == Role::Working) { float a = an ? ph * 2 * PI : 0; setColor(c, ln); plutovg_canvas_set_line_width(c, 4.4f); plutovg_canvas_circle(c, o.x, o.y, 4.6f); plutovg_canvas_stroke(c); setColor(c, bl); plutovg_canvas_set_line_width(c, 2.2f); plutovg_canvas_arc(c, o.x, o.y, 4.6f, a, a + PI * 1.2f, false); plutovg_canvas_stroke(c); }
            else { Pen b; if (r == Role::Help) { setColor(c, ln); plutovg_canvas_circle(c, o.x, o.y, 6.6f); plutovg_canvas_fill(c); setColor(c, bl); plutovg_canvas_set_line_width(c, 1.8f); plutovg_canvas_move_to(c, 21.8f, 21.4f); plutovg_canvas_cubic_to(c, 21.8f, 18, 26.4f, 18, 26.2f, 21.2f); plutovg_canvas_cubic_to(c, 26, 23, 24, 22.8f, 24, 24.6f); plutovg_canvas_stroke(c); plutovg_canvas_circle(c, 24, 27, 1.1f); plutovg_canvas_fill(c); }
                else { if (r == Role::Person) { b.circle({24, 19}, 2.8f); b.round({{19.4f, 28.5f}, {20, 23.4f}, {28, 23.4f}, {28.6f, 28.5f}}, 2.4f); } else { b.circle({24, 20.6f}, 4.6f); b.poly({{20, 22.8f}, {28, 22.8f}, {24, 29.4f}}); } setColor(c, ln); plutovg_canvas_set_line_width(c, 2.6f); plutovg_canvas_stroke_path(c, b.p); setColor(c, bl); plutovg_canvas_fill_path(c, b.p); if (r == Role::Location) { setColor(c, ln); plutovg_canvas_circle(c, 24, 20.6f, 1.7f); plutovg_canvas_fill(c); } } } } }
    if (fx == Fx::Sparkle) for (int i = 0; i < 3; i++) { float p = fmodf(ph + i / 3.f, 1), a = sinf(p * PI); V2 o[3] = {{25, 7}, {6, 25}, {27, 18}}; Pen st; star(st, o[i] + V2{0, -p * 2}, 3.1f * a * I, .7f * a * I, 4, 0); setColor(c, ac.alpha(a)); plutovg_canvas_fill_path(c, st.p); setColor(c, ln.alpha(a * .45f)); plutovg_canvas_set_line_width(c, .5f); plutovg_canvas_stroke_path(c, st.p); }
    plutovg_canvas_restore(c);
}
void drawCursor(plutovg_canvas_t* c, const CursorStyle& s, const CursorLook& k, Role r, float t, V2 o, float px, bool hover, float press) {
    t *= k.speed; plutovg_canvas_save(c); plutovg_canvas_translate(c, o.x, o.y); plutovg_canvas_set_opacity(c, k.opacity);
    if (s.family != Family::Pixel) paintVector(c, s, k, r, t, px, hover, press);
    else { const int N = 24; static thread_local Surface lo; if (!lo.raw()) lo.reset(N, N); lo.clear(); CursorLook q = k; q.shadow = 0; q.opacity = 1; CursorStyle p = s; p.glow = 0; paintVector(lo.canvas(), p, q, r, t, N, false, press); // snap to hard pixels
        uint32_t* d = lo.pixels(); plutovg_matrix_t m; plutovg_canvas_get_matrix(c, &m); float e = px / N * m.a; plutovg_canvas_reset_matrix(c); // whole device pixels, so cells never show seams
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { uint32_t v = d[y * N + x]; float a = (v >> 24) / 255.f; if (a < .5f) continue; Color col{((v >> 16) & 255) / 255.f / a, ((v >> 8) & 255) / 255.f / a, (v & 255) / 255.f / a}; float x0 = std::round(m.e + x * e), y0 = std::round(m.f + y * e), x1 = std::round(m.e + (x + 1) * e), y1 = std::round(m.f + (y + 1) * e); setColor(c, col); plutovg_canvas_fill_rect(c, x0, y0, x1 - x0, y1 - y0); } }
    plutovg_canvas_restore(c);
}
Anim renderRole(const CursorStyle& s, const CursorLook& k, Role r, int px, int fps) {
    Anim a; bool an = isAnimated(s, k, r); int n = an ? std::max(2, (int)std::lround(LOOP_SECONDS * fps)) : 1; CursorLook q = k; q.speed = 1; Surface f(px, px); for (int i = 0; i < n; i++) { f.clear(); drawCursor(f.canvas(), s, q, r, LOOP_SECONDS * i / n, {0, 0}, (float)px); a.frames.push_back({fromSurface(f), std::max(17, (int)std::lround(1000.f / fps / std::max(.1f, k.speed)))}); }
    V2 h = hot32(s.family, r); a.hotX = std::clamp((int)std::lround((h.x + k.hotX) * px / 32), 0, px - 1); a.hotY = std::clamp((int)std::lround((h.y + k.hotY) * px / 32), 0, px - 1); return a;
}
}  // namespace ace
