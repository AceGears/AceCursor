// Thin helpers over plutovg. All drawing in AceCursor goes through these.
#pragma once
#include <plutovg.h>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>

namespace ace {
constexpr float PI = 3.14159265358979f;
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
inline float wrapAngle(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
// Frame-rate independent approach factor.
inline float approach(float rate, float dt) { return 1.f - std::exp(-rate * dt); }

struct V2 { float x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float k) { return {a.x * k, a.y * k}; }
inline float len(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }

struct Color {
    float r = 0, g = 0, b = 0, a = 1;
    static Color hex(uint32_t rgb, float a = 1) {
        return {((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f, a};
    }
    uint32_t rgb() const {
        auto q = [](float v) { return (uint32_t)std::lround(clampf(v, 0, 1) * 255); };
        return q(r) << 16 | q(g) << 8 | q(b);
    }
    Color alpha(float k) const { return {r, g, b, a * k}; }
};
inline Color mix(Color a, Color b, float t) {
    return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), lerp(a.a, b.a, t)};
}
Color fromHsv(float h, float s, float v, float a = 1);  // h in 0..1
void toHsv(Color c, float& h, float& s, float& v);
// Shift used by the brightness / saturation / contrast / tint controls.
struct Grade { float brightness = 1, saturation = 1, contrast = 1; Color tint{1, 1, 1, 0}; };
Color apply(const Grade& g, Color c);

inline plutovg_color_t pv(Color c) { return {c.r, c.g, c.b, c.a}; }
inline void setColor(plutovg_canvas_t* c, Color k) { plutovg_canvas_set_rgba(c, k.r, k.g, k.b, k.a); }
void setLinear(plutovg_canvas_t* c, V2 a, V2 b, Color c0, Color c1);
void setRadial(plutovg_canvas_t* c, V2 center, float r, Color inner, Color outer);

// Owns a premultiplied ARGB surface and its canvas.
class Surface {
public:
    Surface() = default;
    Surface(int w, int h) { reset(w, h); }
    ~Surface() { release(); }
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;
    Surface(Surface&& o) noexcept { std::swap(s_, o.s_); std::swap(c_, o.c_); }
    Surface& operator=(Surface&& o) noexcept { std::swap(s_, o.s_); std::swap(c_, o.c_); return *this; }
    void reset(int w, int h);
    void wrap(uint8_t* data, int w, int h, int stride);
    void clear();
    void release();
    plutovg_canvas_t* canvas() const { return c_; }
    plutovg_surface_t* raw() const { return s_; }
    uint32_t* pixels() const { return (uint32_t*)plutovg_surface_get_data(s_); }
    int width() const { return s_ ? plutovg_surface_get_width(s_) : 0; }
    int height() const { return s_ ? plutovg_surface_get_height(s_) : 0; }
private:
    plutovg_surface_t* s_ = nullptr;
    plutovg_canvas_t* c_ = nullptr;
};
}  // namespace ace
