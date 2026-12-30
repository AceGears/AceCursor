#include "gfx.h"
#include <cstring>
namespace ace {
Color fromHsv(float h, float s, float v, float a) {
    h = (h - std::floor(h)) * 6;
    int i = (int)h; float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    switch (i % 6) {
        case 0: return {v, t, p, a}; case 1: return {q, v, p, a}; case 2: return {p, v, t, a};
        case 3: return {p, q, v, a}; case 4: return {t, p, v, a}; default: return {v, p, q, a};
    }
}
void toHsv(Color c, float& h, float& s, float& v) {
    float mx = std::max({c.r, c.g, c.b}), mn = std::min({c.r, c.g, c.b}), d = mx - mn;
    v = mx; s = mx > 0 ? d / mx : 0; h = 0;
    if (d > 1e-6f) {
        if (mx == c.r) h = (c.g - c.b) / d + (c.g < c.b ? 6 : 0);
        else if (mx == c.g) h = (c.b - c.r) / d + 2;
        else h = (c.r - c.g) / d + 4;
        h /= 6;
    }
}
Color apply(const Grade& g, Color c) {
    float l = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
    auto f = [&](float v, float t) {
        v = l + (v - l) * g.saturation;
        v = (v - .5f) * g.contrast + .5f;
        v *= g.brightness;
        return clampf(lerp(v, t * (0.35f + 0.75f * l), g.tint.a), 0, 1);
    };
    return {f(c.r, g.tint.r), f(c.g, g.tint.g), f(c.b, g.tint.b), c.a};
}
void setLinear(plutovg_canvas_t* c, V2 a, V2 b, Color c0, Color c1) {
    plutovg_gradient_stop_t s[2] = {{0, pv(c0)}, {1, pv(c1)}};
    plutovg_canvas_set_linear_gradient(c, a.x, a.y, b.x, b.y, PLUTOVG_SPREAD_METHOD_PAD, s, 2, nullptr);
}
void setRadial(plutovg_canvas_t* c, V2 p, float r, Color c0, Color c1) {
    plutovg_gradient_stop_t s[2] = {{0, pv(c0)}, {1, pv(c1)}};
    plutovg_canvas_set_radial_gradient(c, p.x, p.y, r, p.x, p.y, 0, PLUTOVG_SPREAD_METHOD_PAD, s, 2, nullptr);
}
void Surface::release() {
    if (c_) plutovg_canvas_destroy(c_);
    if (s_) plutovg_surface_destroy(s_);
    c_ = nullptr; s_ = nullptr;
}
void Surface::reset(int w, int h) {
    release();
    s_ = plutovg_surface_create(std::max(1, w), std::max(1, h));
    c_ = plutovg_canvas_create(s_);
}
void Surface::wrap(uint8_t* d, int w, int h, int stride) {
    release();
    s_ = plutovg_surface_create_for_data(d, w, h, stride);
    c_ = plutovg_canvas_create(s_);
}
void Surface::clear() { if (s_) std::memset(pixels(), 0, (size_t)plutovg_surface_get_stride(s_) * height()); }
}  // namespace ace
