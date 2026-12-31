// Characters drawn from finished frames (2D anime art) instead of the vector rig.
// The frames live in one embedded .acsp pack, see tools/pack_sprites.py. Nothing here reads a file.
#include "rig.h"
#include <webp/decode.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

extern const unsigned char sprite_anime_tabby[];
extern const size_t sprite_anime_tabby_size;

namespace ace {
namespace {
// Where the cat stands inside the square frame, measured on the source art.
constexpr float FRAME_UNITS = 90;                       // frame side at scale 1; the cat is about 78 px tall
constexpr float ANCHOR_X = 330 / 640.f, ANCHOR_Y = 591 / 640.f;
constexpr int FACE_STEPS = 12;                          // widths used while the cat turns around

struct Pack { int size = 0; std::vector<int> first, count; std::vector<const uint8_t*> at; std::vector<uint32_t> len; };

// The pack is ours, but it is still parsed with every length checked.
Pack loadPack(const uint8_t* d, size_t n) {
    Pack p; auto u16 = [&](size_t i) { return (uint32_t)d[i] | (uint32_t)d[i + 1] << 8; };
    auto u32 = [&](size_t i) { return u16(i) | u16(i + 2) << 16; };
    if (n < 10 || memcmp(d, "ACSP", 4) != 0 || u16(4) != 1) return p;
    uint32_t size = u16(6), clips = u16(8); size_t o = 10;
    if (size < 8 || size > 1024 || clips == 0 || clips > 64 || o + clips * 2 > n) return p;
    int total = 0;
    for (uint32_t c = 0; c < clips; c++, o += 2) { p.first.push_back(total); p.count.push_back((int)u16(o)); total += (int)u16(o); }
    if (total <= 0 || total > 4096 || o + (size_t)total * 4 > n) return Pack{};
    size_t data = o + (size_t)total * 4;
    for (int i = 0; i < total; i++) {
        uint32_t l = u32(o + (size_t)i * 4); if (l > n - data) return Pack{};
        p.at.push_back(d + data); p.len.push_back(l); data += l;
    }
    p.size = (int)size; return p;
}
const Pack& pack() { static Pack p = loadPack(sprite_anime_tabby, sprite_anime_tabby_size); return p; }

using Pixels = std::vector<uint32_t>;                   // premultiplied ARGB, size * size

// Frames are decoded when first shown and a few are kept, so memory stays small.
const Pixels* decoded(int index) {
    struct Slot { int index = -1; unsigned used = 0; Pixels px; };
    static Slot slots[8]; static unsigned tick = 0;
    for (auto& s : slots) if (s.index == index) { s.used = ++tick; return &s.px; }
    const Pack& p = pack(); if (index < 0 || index >= (int)p.at.size()) return nullptr;
    int w = 0, h = 0; if (!WebPGetInfo(p.at[index], p.len[index], &w, &h) || w != p.size || h != p.size) return nullptr;
    Slot* s = &slots[0]; for (auto& q : slots) if (q.used < s->used) s = &q;
    s->index = -1; s->px.assign((size_t)w * h, 0);
    if (!WebPDecodeBGRAInto(p.at[index], p.len[index], (uint8_t*)s->px.data(), s->px.size() * 4, w * 4)) return nullptr;
    for (uint32_t& c : s->px) {                          // straight to premultiplied
        uint32_t a = c >> 24; if (a == 255) continue; if (a == 0) { c = 0; continue; }
        uint32_t r = ((c >> 16 & 255) * a + 127) / 255, g = ((c >> 8 & 255) * a + 127) / 255, b = ((c & 255) * a + 127) / 255;
        c = a << 24 | r << 16 | g << 8 | b;
    }
    s->index = index; s->used = ++tick; return &s->px;
}

// One axis of a resize: which source samples feed each output sample, and how much each counts.
struct Axis { std::vector<int> start, count, off; std::vector<float> weight; };
Axis axis(int n, int d, bool mirror) {
    Axis a; a.start.resize(d); a.count.resize(d); a.off.resize(d); float step = (float)n / d;
    for (int i = 0; i < d; i++) {
        int j = mirror ? d - 1 - i : i; float lo = j * step, hi = lo + step; a.off[i] = (int)a.weight.size();
        if (step >= 1) {                                 // shrinking: average everything the output pixel covers
            int s = std::min(n - 1, (int)lo), e = std::max(s + 1, std::min(n, (int)std::ceil(hi)));
            a.start[i] = s; a.count[i] = e - s;
            for (int k = s; k < e; k++) a.weight.push_back(std::max(0.f, std::min(hi, k + 1.f) - std::max(lo, (float)k)) / step);
        } else {                                         // enlarging: blend the two nearest
            float c = (lo + hi) / 2 - .5f; int s = (int)std::floor(c); float f = c - s;
            if (s < 0) { s = 0; f = 0; } if (s > n - 2) { s = n - 2; f = 1; }
            a.start[i] = s; a.count[i] = 2; a.weight.push_back(1 - f); a.weight.push_back(f);
        }
    }
    return a;
}

// Resizes an n x n premultiplied image to dw x dh floats in a, r, g, b order (0..255).
void resize(const uint32_t* src, int n, std::vector<float>& out, int dw, int dh, bool mirror) {
    Axis ax = axis(n, dw, mirror), ay = axis(n, dh, false);
    std::vector<float> tmp((size_t)dw * n * 4); out.assign((size_t)dw * dh * 4, 0);
    for (int y = 0; y < n; y++) for (int x = 0; x < dw; x++) {
        float c[4] = {0, 0, 0, 0}; const float* w = &ax.weight[ax.off[x]]; const uint32_t* s = src + (size_t)y * n + ax.start[x];
        for (int k = 0; k < ax.count[x]; k++) { uint32_t p = s[k]; if (!p) continue; c[0] += w[k] * (p >> 24); c[1] += w[k] * (p >> 16 & 255); c[2] += w[k] * (p >> 8 & 255); c[3] += w[k] * (p & 255); }
        memcpy(&tmp[((size_t)y * dw + x) * 4], c, sizeof c);
    }
    for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) {
        float c[4] = {0, 0, 0, 0}; const float* w = &ay.weight[ay.off[y]];
        for (int k = 0; k < ay.count[y]; k++) { const float* t = &tmp[((size_t)(ay.start[y] + k) * dw + x) * 4]; for (int q = 0; q < 4; q++) c[q] += w[k] * t[q]; }
        memcpy(&out[((size_t)y * dw + x) * 4], c, sizeof c);
    }
}

// Coat colors come from one set of frames. Only the fur's orange hues are changed, so the green eyes
// and the pink ears and nose keep their color.
Color recoat(Color c, const Species& sp) {
    if (sp.coatSat == 1 && sp.coatVal == 1 && sp.coatHue == 0) return c;
    float h, s, v; toHsv(c, h, s, v); float deg = h * 360;
    float w = smooth(clampf((deg - 6) / 8, 0, 1)) * (1 - smooth(clampf((deg - 56) / 10, 0, 1)));
    if (s < .04f) w = 0;                                 // whites of the eyes and highlights have no hue to trust
    if (w <= 0) return c;
    Color o = fromHsv(h + sp.coatHue * w, clampf(s * lerp(1, sp.coatSat, w), 0, 1), clampf(v * lerp(1, sp.coatVal, w), 0, 1), c.a);
    return o;
}

uint32_t hashStyle(const Species& sp, const DrawStyle& st) {
    float f[] = {st.grade.brightness, st.grade.saturation, st.grade.contrast, st.grade.tint.r, st.grade.tint.g, st.grade.tint.b, st.grade.tint.a,
                 st.outline, st.outlineColor.r, st.outlineColor.g, st.outlineColor.b, st.outlineColor.a, st.glow, st.glowColor.r, st.glowColor.g,
                 st.glowColor.b, sp.coatHue, sp.coatSat, sp.coatVal};
    uint32_t h = 2166136261u; const unsigned char* b = (const unsigned char*)f;
    for (size_t i = 0; i < sizeof f; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

struct Built { int a = -1, b = -1, mix = 0, w = 0, h = 0, mirror = 0; uint32_t style = 0; unsigned used = 0; plutovg_surface_t* surf = nullptr; int pad = 0; };

// Grows the shape by `r` pixels (a soft-edged disc), for the border and the glow.
std::vector<float> spread(const std::vector<float>& a, int W, int H, float r) {
    std::vector<float> o(a.size(), 0); int R = (int)std::ceil(r + .5f);
    std::vector<std::pair<int, float>> disc;             // offset within a row-major image, and its weight
    for (int dy = -R; dy <= R; dy++) for (int dx = -R; dx <= R; dx++) { float w = clampf(r + .5f - std::sqrt((float)(dx * dx + dy * dy)), 0, 1); if (w > 0) disc.push_back({dy * W + dx, w}); }
    for (int y = R; y < H - R; y++) for (int x = R; x < W - R; x++) {
        float v = a[(size_t)y * W + x]; if (v <= 0) continue; size_t i = (size_t)y * W + x;
        for (auto& d : disc) { float& t = o[i + d.first]; t = std::max(t, v * d.second); }
    }
    return o;
}
void boxBlur(std::vector<float>& a, int W, int H, int r) {
    if (r < 1) return; std::vector<float> t(a.size()); float k = 1.f / (2 * r + 1);
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < H; y++) { float s = 0; for (int x = -r; x <= r; x++) s += a[(size_t)y * W + std::clamp(x, 0, W - 1)]; for (int x = 0; x < W; x++) { t[(size_t)y * W + x] = s * k; s += a[(size_t)y * W + std::min(W - 1, x + r + 1)] - a[(size_t)y * W + std::max(0, x - r)]; } }
        for (int x = 0; x < W; x++) { float s = 0; for (int y = -r; y <= r; y++) s += t[(size_t)std::clamp(y, 0, H - 1) * W + x]; for (int y = 0; y < H; y++) { a[(size_t)y * W + x] = s * k; s += t[(size_t)std::min(H - 1, y + r + 1) * W + x] - t[(size_t)std::max(0, y - r) * W + x]; } }
    }
}

// Builds the picture that is copied to the screen: the frame at its final size, recolored, with its
// border and glow. `px` is device pixels per unit of character scale.
void build(Built& e, const Species& sp, const DrawStyle& st, const Pixels& A, const Pixels* B, float px) {
    int n = pack().size; const uint32_t* src = A.data(); Pixels mixed;
    if (B && e.mix > 0) {
        mixed.resize(A.size()); uint32_t m = (uint32_t)e.mix * 256 / 16;
        for (size_t i = 0; i < A.size(); i++) {
            uint32_t p = A[i], q = (*B)[i];
            uint32_t rb = ((p & 0xff00ff) * (256 - m) + (q & 0xff00ff) * m) >> 8 & 0xff00ff;
            uint32_t ag = ((p >> 8 & 0xff00ff) * (256 - m) + (q >> 8 & 0xff00ff) * m) & 0xff00ff00;
            mixed[i] = rb | ag;
        }
        src = mixed.data();
    }
    std::vector<float> f; resize(src, n, f, e.w, e.h, e.mirror != 0);
    bool graded = st.grade.brightness != 1 || st.grade.saturation != 1 || st.grade.contrast != 1 || st.grade.tint.a > 0;
    bool coat = sp.coatSat != 1 || sp.coatVal != 1 || sp.coatHue != 0;
    if (graded || coat) for (size_t i = 0; i < f.size(); i += 4) {
        float a = f[i]; if (a < 1) continue;
        Color c{f[i + 1] / a, f[i + 2] / a, f[i + 3] / a, 1}; c = recoat(c, sp); if (graded) c = apply(st.grade, c);
        f[i + 1] = clampf(c.r, 0, 1) * a; f[i + 2] = clampf(c.g, 0, 1) * a; f[i + 3] = clampf(c.b, 0, 1) * a;
    }
    float border = st.outline * .55f * px, glowR = st.glow * 3.2f * px;
    int pad = (int)std::ceil(border + 1) + (st.glow > 0 ? (int)std::ceil(glowR * 2.4f) + 1 : 0) + 1;
    int W = e.w + 2 * pad, H = e.h + 2 * pad;
    std::vector<float> alpha((size_t)W * H, 0);
    for (int y = 0; y < e.h; y++) for (int x = 0; x < e.w; x++) alpha[(size_t)(y + pad) * W + x + pad] = f[((size_t)y * e.w + x) * 4] / 255;
    std::vector<float> edge = border > .05f ? spread(alpha, W, H, border) : alpha, halo;
    if (st.glow > 0) { halo = spread(alpha, W, H, glowR * .5f); boxBlur(halo, W, H, std::max(1, (int)(glowR * .6f))); }
    Color line = st.outlineColor.a > 0 ? st.outlineColor : sp.outline, gc = st.glowColor;
    if (e.surf) plutovg_surface_destroy(e.surf);
    e.surf = plutovg_surface_create(W, H); e.pad = pad;
    uint32_t* out = (uint32_t*)plutovg_surface_get_data(e.surf); int stride = plutovg_surface_get_stride(e.surf) / 4;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        size_t i = (size_t)y * W + x; float a = 0, r = 0, g = 0, b = 0;      // premultiplied, 0..1
        auto over = [&](float sa, float sr, float sg, float sb) { r = sr + r * (1 - sa); g = sg + g * (1 - sa); b = sb + b * (1 - sa); a = sa + a * (1 - sa); };
        if (st.glow > 0) { float ga = clampf(halo[i] * 1.5f * std::min(1.f, st.glow), 0, 1); over(ga, gc.r * ga, gc.g * ga, gc.b * ga); }
        if (border > .05f) { float ea = edge[i]; over(ea, line.r * ea, line.g * ea, line.b * ea); }
        int sx = x - pad, sy = y - pad;
        if (sx >= 0 && sy >= 0 && sx < e.w && sy < e.h) { const float* p = &f[((size_t)sy * e.w + sx) * 4]; over(p[0] / 255, p[1] / 255, p[2] / 255, p[3] / 255); }
        auto q = [](float v) { return (uint32_t)std::lround(clampf(v, 0, 1) * 255); };
        uint32_t A8 = q(a); out[(size_t)y * stride + x] = A8 << 24 | std::min(A8, q(r)) << 16 | std::min(A8, q(g)) << 8 | std::min(A8, q(b));
    }
}

Built* built(const Species& sp, const DrawStyle& st, int ia, int ib, int mix, int w, int h, bool mirror, float px) {
    static Built cache[14]; static unsigned tick = 0; uint32_t style = hashStyle(sp, st);
    if (mix == 0) ib = -1; if (mix >= 16) { ia = ib; ib = -1; mix = 0; }
    for (auto& e : cache) if (e.surf && e.a == ia && e.b == ib && e.mix == mix && e.w == w && e.h == h && e.mirror == (int)mirror && e.style == style) { e.used = ++tick; return &e; }
    const Pixels* A = decoded(ia); if (!A) return nullptr; Pixels keep = *A;      // decoding B may evict A
    const Pixels* B = ib >= 0 ? decoded(ib) : nullptr; if (ib >= 0 && !B) return nullptr;
    Built* e = &cache[0]; for (auto& q : cache) if (q.used < e->used) e = &q;
    e->a = ia; e->b = ib; e->mix = mix; e->w = w; e->h = h; e->mirror = mirror; e->style = style; e->used = ++tick;
    build(*e, sp, st, keep, B, px); return e;
}

int frameIndex(int clip, float frame) {
    const Pack& p = pack(); clip = std::clamp(clip, 0, (int)p.count.size() - 1);
    return p.first[clip] + std::clamp((int)std::floor(frame + 1e-3f), 0, p.count[clip] - 1);
}
}  // namespace

int spriteFrames(int clip) { const Pack& p = pack(); return p.size && clip >= 0 && clip < (int)p.count.size() ? p.count[clip] : 0; }

SpriteView spriteStill(const Pose& p, float heading) {
    SpriteView v; v.face = cosf(heading) >= -.01f ? 1.f : -1.f; v.lift = p.lift;
    if (p.chestZ < 14) { v.clip = ClipSleep; v.frame = 9; } else if (p.hipZ < 14) { v.clip = ClipSit; v.frame = 15; }
    return v;
}

void drawSprite(plutovg_canvas_t* cv, const Species& sp, const SpriteView& v, V2 ground, float scale, const DrawStyle& st) {
    const Pack& p = pack(); if (!p.size) return;
    plutovg_matrix_t m; plutovg_canvas_get_matrix(cv, &m);
    float dev = std::sqrt(std::fabs(m.a * m.d - m.b * m.c)), px = scale * dev;
    if (st.shadow > 0) {                                 // a soft patch on the ground, drawn in the caller's space
        float rx = 27 * scale, ry = 6.5f * scale, k = clampf(1 - v.lift / 60, .35f, 1);
        plutovg_canvas_save(cv); plutovg_canvas_translate(cv, ground.x, ground.y + 1.5f * scale); plutovg_canvas_scale(cv, 1, ry / rx);
        setRadial(cv, {0, 0}, rx * k, Color{.05f, .04f, .1f, .30f * std::min(st.shadow, 2.f) * k * st.opacity}, Color{.05f, .04f, .1f, 0});
        plutovg_canvas_circle(cv, 0, 0, rx * k); plutovg_canvas_fill(cv); plutovg_canvas_restore(cv);
    }
    int h = std::max(4, (int)std::lround(FRAME_UNITS * px));
    int steps = std::clamp((int)std::lround(std::fabs(v.face) * FACE_STEPS), 4, FACE_STEPS);   /* never thinner than a third */ bool mirror = v.face < 0;
    int w = std::max(2, h * steps / FACE_STEPS);
    int mix = v.clipB >= 0 ? std::clamp((int)std::lround(v.mix * 16), 0, 16) : 0;
    Built* e = built(sp, st, frameIndex(v.clip, v.frame), v.clipB >= 0 ? frameIndex(v.clipB, v.frameB) : -1, mix, w, h, mirror, px);
    if (!e) return;
    float gx = m.a * ground.x + m.c * ground.y + m.e, gy = m.b * ground.x + m.d * ground.y + m.f - v.lift * px;
    float x0 = std::round(gx - (mirror ? 1 - ANCHOR_X : ANCHOR_X) * w) - e->pad, y0 = std::round(gy - ANCHOR_Y * h) - e->pad;
    int W = plutovg_surface_get_width(e->surf), H = plutovg_surface_get_height(e->surf);
    // Copied pixel for pixel at a whole-pixel position: the art was already filtered to this size.
    plutovg_canvas_save(cv); plutovg_canvas_reset_matrix(cv);
    plutovg_matrix_t t; plutovg_matrix_init_translate(&t, x0, y0);
    plutovg_canvas_set_texture(cv, e->surf, PLUTOVG_TEXTURE_TYPE_PLAIN, st.opacity, &t);
    plutovg_canvas_rect(cv, x0, y0, (float)W, (float)H); plutovg_canvas_fill(cv);
    plutovg_canvas_restore(cv);
}
}  // namespace ace
