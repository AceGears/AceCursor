#include "codec.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <nlohmann/json.hpp>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_PSD
#define STBI_NO_TGA
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_MAX_DIMENSIONS 2048
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#include <stb_image_write.h>
#include <plutosvg.h>
#include <webp/decode.h>
#include <webp/demux.h>
#include <webp/encode.h>
#include <webp/mux.h>

namespace ace {
static const char* RID[] = {"normal", "help", "working", "busy", "precision", "text", "pen", "unavailable", "size-ns", "size-we", "size-nwse", "size-nesw", "move", "link", "alternate", "location", "person"};
static const char* RNAME[] = {"Normal select", "Help select", "Working in background", "Busy", "Precision select", "Text select", "Handwriting", "Unavailable", "Vertical resize", "Horizontal resize", "Diagonal resize 1", "Diagonal resize 2", "Move", "Link select", "Alternate select", "Location select", "Person select"};
const char* roleId(Role r) { return RID[(int)r]; }
const char* roleName(Role r) { return RNAME[(int)r]; }

namespace {
uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
uint16_t le16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }
struct Out { Bytes b; void u8(int v) { b.push_back((uint8_t)v); } void l16(int v) { u8(v); u8(v >> 8); } void l32(uint32_t v) { l16(v & 0xffff); l16(v >> 16); } void B32(uint32_t v) { u8(v >> 24); u8(v >> 16); u8(v >> 8); u8(v); } void B16(int v) { u8(v >> 8); u8(v); } void raw(const void* p, size_t n) { auto q = (const uint8_t*)p; b.insert(b.end(), q, q + n); } void tag(const char* s) { raw(s, 4); } };
uint32_t crc(const uint8_t* p, size_t n, uint32_t c = 0) { static uint32_t T[256]; if (!T[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; T[i] = k; } c = ~c; while (n--) c = T[(c ^ *p++) & 255] ^ (c >> 8); return ~c; }
bool okDim(int64_t w, int64_t h) { return w > 0 && h > 0 && w <= MAX_DIM && h <= MAX_DIM; }
bool decodeStill(const uint8_t* p, size_t n, Image& o) { int w, h, c; if (!stbi_info_from_memory(p, (int)n, &w, &h, &c) || !okDim(w, h)) return false; uint8_t* d = stbi_load_from_memory(p, (int)n, &w, &h, &c, 4); if (!d) return false; o = Image(w, h); memcpy(o.px.data(), d, o.px.size()); stbi_image_free(d); return true; }
void over(Image& dst, const Image& s, int ox, int oy, bool blendIt) {
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) { int X = x + ox, Y = y + oy; if (X < 0 || Y < 0 || X >= dst.w || Y >= dst.h) continue; const uint8_t* a = s.at(x, y); uint8_t* b = dst.at(X, Y);
        if (!blendIt || a[3] == 255) memcpy(b, a, 4); else if (a[3]) { float sa = a[3] / 255.f, da = b[3] / 255.f, oa = sa + da * (1 - sa); for (int k = 0; k < 3; k++) b[k] = (uint8_t)((a[k] * sa + b[k] * da * (1 - sa)) / oa + .5f); b[3] = (uint8_t)(oa * 255 + .5f); } }
}
void chunk(Out& o, const char* t, const Bytes& d) { o.B32((uint32_t)d.size()); size_t s = o.b.size(); o.tag(t); o.raw(d.data(), d.size()); o.B32(crc(&o.b[s], d.size() + 4)); }
const uint8_t PNGSIG[8] = {137, 80, 78, 71, 13, 10, 26, 10};

// APNG: rebuild each frame as a stand-alone PNG and let the still decoder check it.
bool decodeApng(const Bytes& in, Anim& out, std::string& err) {
    Bytes ihdr, shared; bool has = false; int W = 0, H = 0; size_t at = 8; struct Ctl { int w = 0, h = 0, x = 0, y = 0, ms = 100, disp = 0, bl = 0; } c; Bytes data; bool open = false; Image canvas, prev; size_t total = 0;
    auto flush = [&]() -> bool { if (!open) return true; open = false; if (data.empty()) return true; Out o; o.raw(PNGSIG, 8); Bytes h = ihdr; for (int i = 0; i < 4; i++) { h[i] = c.w >> (24 - 8 * i); h[4 + i] = c.h >> (24 - 8 * i); } chunk(o, "IHDR", h); o.raw(shared.data(), shared.size()); chunk(o, "IDAT", data); chunk(o, "IEND", {}); data.clear();
        Image f; if (!decodeStill(o.b.data(), o.b.size(), f)) return false; if (c.disp == 2) prev = canvas; over(canvas, f, c.x, c.y, c.bl == 1); total += (size_t)W * H; if (out.frames.size() >= MAX_FRAMES || total > MAX_PIXELS) return false; out.frames.push_back({canvas, c.ms});
        if (c.disp == 1) over(canvas, Image(c.w, c.h), c.x, c.y, false); else if (c.disp == 2) canvas = prev; return true; };
    while (at + 12 <= in.size()) { uint32_t n = be32(&in[at]); if (n > in.size() - at - 12) break; const uint8_t* d = &in[at + 8]; std::string t((const char*)&in[at + 4], 4);
        if (t == "IHDR") { if (n != 13) break; ihdr.assign(d, d + n); W = be32(d); H = be32(d + 4); if (!okDim(W, H)) { err = "That image is larger than 2048 x 2048."; return false; } canvas = Image(W, H); }
        else if (t == "acTL") has = true; else if (t == "PLTE" || t == "tRNS") shared.insert(shared.end(), &in[at], &in[at] + n + 12);
        else if (t == "fcTL" && n >= 26) { if (!flush()) { err = "One of the animation frames is damaged."; return false; } int64_t w = be32(d + 4), h = be32(d + 8), x = be32(d + 12), y = be32(d + 16); int nu = d[20] << 8 | d[21], de = d[22] << 8 | d[23]; if (!okDim(w, h) || x < 0 || y < 0 || x + w > W || y + h > H) { err = "One of the animation frames is outside the image."; return false; } c = {(int)w, (int)h, (int)x, (int)y, std::max(10, nu * 1000 / (de ? de : 100)), d[24], d[25]}; open = true; }
        else if (t == "IDAT" && open) data.insert(data.end(), d, d + n); else if (t == "fdAT" && open && n > 4) data.insert(data.end(), d + 4, d + n);
        at += n + 12; if (t == "IEND") break; }
    if (!has) return false; if (!flush()) { err = "One of the animation frames is damaged."; return false; } return !out.empty();
}
bool decodeGif(const Bytes& in, Anim& out, std::string& err) {
    int w = le16(&in[6]), h = le16(&in[8]); if (!okDim(w, h)) { err = "That GIF is larger than 2048 x 2048."; return false; }
    // Count frames before decoding so a tiny file cannot expand without bound.
    size_t at = 13; if (in[10] & 128) at += 3u << ((in[10] & 7) + 1); size_t frames = 0; while (at < in.size() && in[at] != 0x3B) { if (in[at] == 0x21) at += 2; else if (in[at] == 0x2C) { if (at + 10 > in.size()) break; uint8_t f = in[at + 9]; at += 10; if (f & 128) at += 3u << ((f & 7) + 1); at++; frames++; } else break; while (at < in.size() && in[at]) at += in[at] + 1; at++; }
    if (frames > MAX_FRAMES || frames * w * h > MAX_PIXELS) { err = "That GIF has too many frames to use as a cursor."; return false; }
    int* d = nullptr; int z, c; uint8_t* p = stbi_load_gif_from_memory(in.data(), (int)in.size(), &d, &w, &h, &z, &c, 4); if (!p) { err = "That GIF is damaged."; return false; }
    for (int i = 0; i < z; i++) { Frame f; f.img = Image(w, h); memcpy(f.img.px.data(), p + (size_t)i * w * h * 4, f.img.px.size()); f.ms = d && d[i] > 10 ? d[i] : 100; out.frames.push_back(std::move(f)); } stbi_image_free(p); free(d); return true;
}
bool decodeWebp(const Bytes& in, Anim& out, std::string& err) {
    WebPData wd{in.data(), in.size()}; WebPAnimDecoderOptions op; WebPAnimDecoderOptionsInit(&op); op.color_mode = MODE_RGBA; int w = 0, h = 0; if (!WebPGetInfo(in.data(), in.size(), &w, &h) || !okDim(w, h)) { err = "That WebP is damaged or too large."; return false; }
    WebPAnimDecoder* d = WebPAnimDecoderNew(&wd, &op); if (!d) { err = "That WebP is damaged."; return false; } WebPAnimInfo i; WebPAnimDecoderGetInfo(d, &i); bool ok = okDim(i.canvas_width, i.canvas_height) && i.frame_count <= MAX_FRAMES && (size_t)i.frame_count * i.canvas_width * i.canvas_height <= MAX_PIXELS; int last = 0;
    while (ok && WebPAnimDecoderHasMoreFrames(d)) { uint8_t* b; int ts; if (!WebPAnimDecoderGetNext(d, &b, &ts)) { ok = false; break; } Frame f; f.img = Image(i.canvas_width, i.canvas_height); memcpy(f.img.px.data(), b, f.img.px.size()); f.ms = std::max(10, ts - last); last = ts; out.frames.push_back(std::move(f)); }
    WebPAnimDecoderDelete(d); if (!ok) err = "That WebP is damaged or too large."; return ok && !out.empty();
}
// One ICO/CUR directory: choose the largest entry.
bool decodeIco(const uint8_t* p, size_t n, Anim& out, std::string& err) {
    if (n < 6) return false; int cnt = le16(p + 4), type = le16(p + 2), best = -1, bw = 0; if (cnt < 1 || cnt > 64 || 6u + cnt * 16u > n) { err = "That cursor file is damaged."; return false; }
    for (int i = 0; i < cnt; i++) { int w = p[6 + i * 16]; if (!w) w = 256; if (w > bw) bw = w, best = i; } const uint8_t* e = p + 6 + best * 16; uint32_t sz = le32(e + 8), of = le32(e + 12); if (of > n || sz > n - of || sz < 40) { err = "That cursor file is damaged."; return false; } const uint8_t* d = p + of; Image im;
    if (!memcmp(d, PNGSIG, 8)) { if (!decodeStill(d, sz, im)) { err = "That cursor file is damaged."; return false; } }
    else { int hs = le32(d), w = (int32_t)le32(d + 4), h2 = (int32_t)le32(d + 8), h = h2 / 2, bpp = le16(d + 14), cu = le32(d + 32); if (hs != 40 || !okDim(w, h) || le32(d + 16) != 0 || !(bpp == 1 || bpp == 4 || bpp == 8 || bpp == 24 || bpp == 32)) { err = "That cursor uses a format AceCursor can't read."; return false; }
        size_t pal = bpp <= 8 ? (cu > 0 && cu <= 256 ? cu : 1u << bpp) : 0, st = ((size_t)w * bpp + 31) / 32 * 4, ms = ((size_t)w + 31) / 32 * 4, need = 40 + pal * 4 + st * h + ms * h; bool mask = need <= sz; if (40 + pal * 4 + st * h > sz) { err = "That cursor file is cut short."; return false; }
        const uint8_t *P = d + 40, *X = P + pal * 4, *M = X + st * h; im = Image(w, h); bool any = false;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const uint8_t* r = X + st * (h - 1 - y); uint8_t* o = im.at(x, y); if (bpp >= 24) { const uint8_t* q = r + x * bpp / 8; o[0] = q[2]; o[1] = q[1]; o[2] = q[0]; o[3] = bpp == 32 ? q[3] : 255; if (bpp == 32 && q[3]) any = true; } else { unsigned v = bpp == 8 ? r[x] : bpp == 4 ? (x & 1 ? r[x / 2] & 15 : r[x / 2] >> 4) : (r[x / 8] >> (7 - x % 8)) & 1; if (v < pal) { o[0] = P[v * 4 + 2]; o[1] = P[v * 4 + 1]; o[2] = P[v * 4]; } o[3] = 255; } }
        if (mask && !any) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) im.at(x, y)[3] = (M[ms * (h - 1 - y) + x / 8] >> (7 - x % 8)) & 1 ? 0 : 255; }
    if (type == 2) { out.hotX = std::min<int>(le16(e + 4), im.w - 1); out.hotY = std::min<int>(le16(e + 6), im.h - 1); } out.frames.push_back({std::move(im), 100}); return true;
}
bool decodeAni(const Bytes& in, Anim& out, std::string& err) {
    std::vector<Anim> fr; std::vector<uint32_t> rate, seq; uint32_t def = 6; size_t total = 0;
    auto walk = [&](auto& self, size_t a, size_t e, int depth) -> bool { while (a + 8 <= e) { uint32_t n = le32(&in[a + 4]); if (n > e - a - 8) return depth == 0; const uint8_t* d = &in[a + 8]; if (!memcmp(&in[a], "LIST", 4) && n >= 4 && depth < 2) { if (!self(self, a + 12, a + 8 + n, depth + 1)) return false; } else if (!memcmp(&in[a], "anih", 4) && n >= 36) def = le32(d + 28); else if (!memcmp(&in[a], "rate", 4) && n / 4 <= MAX_FRAMES) for (uint32_t i = 0; i < n / 4; i++) rate.push_back(le32(d + i * 4)); else if (!memcmp(&in[a], "seq ", 4) && n / 4 <= MAX_FRAMES) for (uint32_t i = 0; i < n / 4; i++) seq.push_back(le32(d + i * 4)); else if (!memcmp(&in[a], "icon", 4)) { Anim f; if (fr.size() >= MAX_FRAMES || !decodeIco(d, n, f, err)) return false; total += f.frames[0].img.px.size() / 4; if (total > MAX_PIXELS) return false; fr.push_back(std::move(f)); } a += 8 + n + (n & 1); } return true; };
    if (!walk(walk, 12, in.size(), 0) || fr.empty()) { if (err.empty()) err = "That animated cursor is damaged."; return false; } if (seq.empty()) for (uint32_t i = 0; i < fr.size(); i++) seq.push_back(i); out.hotX = fr[0].hotX; out.hotY = fr[0].hotY; int W = fr[0].w(), H = fr[0].h();
    for (size_t i = 0; i < seq.size(); i++) { if (seq[i] >= fr.size()) continue; Frame f = fr[seq[i]].frames[0]; if (f.img.w != W || f.img.h != H) f.img = resized(f.img, W, H); f.ms = std::max(10u, std::min(10000u, (i < rate.size() ? rate[i] : def)) * 1000 / 60); out.frames.push_back(std::move(f)); } return !out.empty();
}
bool decodeSvg(const Bytes& in, Anim& out, std::string& err) {
    plutosvg_document_t* d = plutosvg_document_load_from_data((const char*)in.data(), (int)in.size(), 256, 256, nullptr, nullptr); if (!d) { err = "That SVG couldn't be read."; return false; } float w = plutosvg_document_get_width(d), h = plutosvg_document_get_height(d); if (!(w > 0 && h > 0)) w = h = 256; float k = 256 / std::max(w, h); int W = std::max(1, (int)std::lround(w * k)), H = std::max(1, (int)std::lround(h * k)); plutovg_surface_t* s = plutosvg_document_render_to_surface(d, nullptr, W, H, nullptr, nullptr, nullptr); plutosvg_document_destroy(d); if (!s) { err = "That SVG couldn't be drawn."; return false; }
    Image im(W, H); plutovg_convert_argb_to_rgba(im.px.data(), plutovg_surface_get_data(s), W, H, plutovg_surface_get_stride(s)); plutovg_surface_destroy(s); out.frames.push_back({std::move(im), 100}); return true;
}
}  // namespace

bool decodeAny(const Bytes& in, Anim& out, std::string& err) {
    out = {}; err.clear(); if (in.size() < 16) { err = "That file is empty or too short."; return false; } if (in.size() > MAX_FILE) { err = "That file is over 64 MB."; return false; }
    if (!memcmp(in.data(), PNGSIG, 8)) { if (decodeApng(in, out, err)) return true; if (!err.empty()) return false; out = {}; }
    else if (!memcmp(in.data(), "GIF8", 4)) return decodeGif(in, out, err);
    else if (!memcmp(in.data(), "RIFF", 4) && !memcmp(&in[8], "WEBP", 4)) return decodeWebp(in, out, err);
    else if (!memcmp(in.data(), "RIFF", 4) && !memcmp(&in[8], "ACON", 4)) return decodeAni(in, out, err);
    else if (in[0] == 0 && in[1] == 0 && (in[2] == 1 || in[2] == 2) && in[3] == 0) return decodeIco(in.data(), in.size(), out, err);
    else { std::string head((const char*)in.data(), std::min<size_t>(in.size(), 1024)); if (head.find("<svg") != std::string::npos || head.find("<?xml") != std::string::npos) return decodeSvg(in, out, err); }
    Image im; if (!decodeStill(in.data(), in.size(), im)) { err = "AceCursor doesn't recognise that file, or it is larger than 2048 x 2048."; return false; } out.frames.push_back({std::move(im), 100}); return true;
}
Image fromSurface(const Surface& s) { Image i(s.width(), s.height()); plutovg_convert_argb_to_rgba(i.px.data(), (uint8_t*)s.pixels(), i.w, i.h, plutovg_surface_get_stride(s.raw())); return i; }
void toSurface(const Image& i, Surface& s) { s.reset(i.w, i.h); plutovg_convert_rgba_to_argb((uint8_t*)s.pixels(), i.px.data(), i.w, i.h, i.w * 4); }
Image resized(const Image& s, int w, int h) { // area average when shrinking, bilinear when growing; alpha-weighted
    Image o(w, h); float sx = (float)s.w / w, sy = (float)s.h / h, rx = std::max(1.f, sx), ry = std::max(1.f, sy);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float cx = (x + .5f) * sx - .5f, cy = (y + .5f) * sy - .5f, r = 0, g = 0, b = 0, a = 0, W = 0; for (int j = (int)std::ceil(cy - ry); j <= cy + ry; j++) for (int i = (int)std::ceil(cx - rx); i <= cx + rx; i++) { float k = std::max(0.f, 1 - std::fabs(i - cx) / rx) * std::max(0.f, 1 - std::fabs(j - cy) / ry); if (k <= 0) continue; W += k; if (i < 0 || j < 0 || i >= s.w || j >= s.h) { continue; } const uint8_t* p = s.at(i, j); float q = k * p[3]; r += p[0] * q; g += p[1] * q; b += p[2] * q; a += q; } uint8_t* d = o.at(x, y); if (a > 0) { d[0] = (uint8_t)(r / a + .5f); d[1] = (uint8_t)(g / a + .5f); d[2] = (uint8_t)(b / a + .5f); d[3] = (uint8_t)clampf(a / W + .5f, 0, 255); } } return o;
}
Image cropped(const Image& s, int x, int y, int w, int h) { Image o(std::max(1, w), std::max(1, h)); for (int j = 0; j < o.h; j++) for (int i = 0; i < o.w; i++) if (i + x >= 0 && j + y >= 0 && i + x < s.w && j + y < s.h) memcpy(o.at(i, j), s.at(i + x, j + y), 4); return o; }

static Bytes deflated(const Bytes& raw) { int n = 0; uint8_t* z = stbi_zlib_compress((uint8_t*)raw.data(), (int)raw.size(), &n, 8); Bytes b(z, z + n); STBIW_FREE(z); return b; }
static Bytes scan(const Image& i) { // up-filter rows: small and fast for flat art
    Bytes r; r.reserve(i.px.size() + i.h); for (int y = 0; y < i.h; y++) { r.push_back(y ? 2 : 0); const uint8_t *p = i.at(0, y), *q = y ? i.at(0, y - 1) : nullptr; for (int x = 0; x < i.w * 4; x++) r.push_back(q ? p[x] - q[x] : p[x]); } return deflated(r); }
static Bytes ihdr(int w, int h) { Out o; o.B32(w); o.B32(h); o.u8(8); o.u8(6); o.u8(0); o.u8(0); o.u8(0); return o.b; }
Bytes encodePng(const Image& i) { Out o; o.raw(PNGSIG, 8); chunk(o, "IHDR", ihdr(i.w, i.h)); chunk(o, "IDAT", scan(i)); chunk(o, "IEND", {}); return o.b; }
Bytes encodeApng(const Anim& a) { Out o; o.raw(PNGSIG, 8); chunk(o, "IHDR", ihdr(a.w(), a.h())); { Out c; c.B32((uint32_t)a.frames.size()); c.B32(0); chunk(o, "acTL", c.b); } uint32_t sq = 0; for (size_t i = 0; i < a.frames.size(); i++) { Out c; c.B32(sq++); c.B32(a.w()); c.B32(a.h()); c.B32(0); c.B32(0); c.B16(std::min(65535, a.frames[i].ms)); c.B16(1000); c.u8(0); c.u8(0); chunk(o, "fcTL", c.b); Bytes z = scan(a.frames[i].img); if (!i) chunk(o, "IDAT", z); else { Out f; f.B32(sq++); f.raw(z.data(), z.size()); chunk(o, "fdAT", f.b); } } chunk(o, "IEND", {}); return o.b; }
Bytes encodeCur(const std::vector<Image>& v, float hx, float hy) {
    Out o; o.l16(0); o.l16(2); o.l16((int)v.size()); size_t off = 6 + 16 * v.size(); for (auto& i : v) { size_t sz = 40 + (size_t)i.w * i.h * 4 + (size_t)(i.w + 31) / 32 * 4 * i.h; o.u8(i.w >= 256 ? 0 : i.w); o.u8(i.h >= 256 ? 0 : i.h); o.u8(0); o.u8(0); o.l16(std::min(i.w - 1, (int)std::lround(hx * i.w))); o.l16(std::min(i.h - 1, (int)std::lround(hy * i.h))); o.l32((uint32_t)sz); o.l32((uint32_t)off); off += sz; }
    for (auto& i : v) { o.l32(40); o.l32(i.w); o.l32(i.h * 2); o.l16(1); o.l16(32); for (int k = 0; k < 6; k++) o.l32(0); for (int y = i.h - 1; y >= 0; y--) for (int x = 0; x < i.w; x++) { auto p = i.at(x, y); o.u8(p[2]); o.u8(p[1]); o.u8(p[0]); o.u8(p[3]); } for (int y = i.h - 1; y >= 0; y--) { Bytes m((i.w + 31) / 32 * 4); for (int x = 0; x < i.w; x++) if (i.at(x, y)[3] < 8) m[x / 8] |= 128 >> (x % 8); o.raw(m.data(), m.size()); } } return o.b;
}
Bytes encodeAni(const Anim& a, const std::vector<int>& sizes) {
    float hx = (float)a.hotX / a.w(), hy = (float)a.hotY / a.h(); Out li; li.tag("fram"); for (auto& f : a.frames) { std::vector<Image> v; for (int s : sizes) v.push_back(s == f.img.w && s == f.img.h ? f.img : resized(f.img, s, s)); Bytes c = encodeCur(v, hx, hy); li.tag("icon"); li.l32((uint32_t)c.size()); li.raw(c.data(), c.size()); if (c.size() & 1) li.u8(0); }
    int n = (int)a.frames.size(); Out o; o.tag("RIFF"); o.l32(0); o.tag("ACON"); o.tag("anih"); o.l32(36); o.l32(36); o.l32(n); o.l32(n); for (int i = 0; i < 4; i++) o.l32(0); o.l32(6); o.l32(1); o.tag("rate"); o.l32(n * 4); for (auto& f : a.frames) o.l32(std::max(1, (int)std::lround(f.ms * 60 / 1000.f))); o.tag("LIST"); o.l32((uint32_t)li.b.size()); o.raw(li.b.data(), li.b.size()); uint32_t s = (uint32_t)o.b.size() - 8; for (int i = 0; i < 4; i++) o.b[4 + i] = s >> (8 * i); return o.b;
}
Bytes encodeGif(const Anim& a) {
    // One palette for the whole loop (median cut) keeps colours steady between frames.
    std::map<int, int> hist; for (auto& f : a.frames) for (size_t i = 0; i < f.img.px.size(); i += 4) if (f.img.px[i + 3] >= 128) hist[(f.img.px[i] >> 3) << 10 | (f.img.px[i + 1] >> 3) << 5 | f.img.px[i + 2] >> 3]++;
    struct E { int c[3], n; }; std::vector<std::vector<E>> box(1); for (auto& [k, n] : hist) box[0].push_back({{k >> 10 & 31, k >> 5 & 31, k & 31}, n}); if (box[0].empty()) box[0].push_back({{0, 0, 0}, 1});
    while (box.size() < 255) { int bi = -1, ax = 0; double bs = 0; for (size_t i = 0; i < box.size(); i++) if (box[i].size() > 1) for (int k = 0; k < 3; k++) { int lo = 99, hi = 0; double n = 0; for (auto& e : box[i]) lo = std::min(lo, e.c[k]), hi = std::max(hi, e.c[k]), n += e.n; double s = (hi - lo) * std::pow(n, .4); if (s > bs) bs = s, bi = (int)i, ax = k; } if (bi < 0) break; auto& b = box[bi]; std::sort(b.begin(), b.end(), [&](const E& x, const E& y) { return x.c[ax] < y.c[ax]; }); long tot = 0, acc = 0; for (auto& e : b) tot += e.n; size_t m = 0; while (m + 1 < b.size() && (acc += b[m].n) * 2 < tot) m++; m = std::max<size_t>(1, std::min(m + 1, b.size() - 1)); std::vector<E> r(b.begin() + m, b.end()); b.resize(m); box.push_back(std::move(r)); }
    std::vector<uint8_t> map(32768, 0); uint8_t pal[768] = {}; for (size_t i = 0; i < box.size(); i++) { double s[3] = {}, n = 0; for (auto& e : box[i]) { for (int k = 0; k < 3; k++) s[k] += (double)e.c[k] * e.n; n += e.n; map[e.c[0] << 10 | e.c[1] << 5 | e.c[2]] = (uint8_t)(i + 1); } for (int k = 0; k < 3; k++) pal[(i + 1) * 3 + k] = (uint8_t)std::min(255., s[k] / n * 255 / 31 + .5); }
    Out o; o.raw("GIF89a", 6); o.l16(a.w()); o.l16(a.h()); o.u8(0xF7); o.u8(0); o.u8(0); o.raw(pal, 768); o.raw("\x21\xFF\x0BNETSCAPE2.0\x03\x01\0\0\0", 19);
    for (auto& f : a.frames) { o.raw("\x21\xF9\x04\x09", 4); o.l16(std::max(2, f.ms / 10)); o.u8(0); o.u8(0); o.u8(0x2C); o.l16(0); o.l16(0); o.l16(a.w()); o.l16(a.h()); o.u8(0); o.u8(8); Bytes bits; uint32_t acc = 0; int nb = 0, w = 9, next = 258; auto put = [&](int c) { acc |= (uint32_t)c << nb; nb += w; while (nb >= 8) { bits.push_back((uint8_t)acc); acc >>= 8; nb -= 8; } }; std::map<int, int> d; put(256); int cur = -1; for (size_t i = 0; i < f.img.px.size(); i += 4) { auto p = &f.img.px[i]; int v = p[3] < 128 ? 0 : map[(p[0] >> 3) << 10 | (p[1] >> 3) << 5 | p[2] >> 3]; if (cur < 0) { cur = v; continue; } auto it = d.find(cur << 8 | v); if (it != d.end()) { cur = it->second; continue; } put(cur); if (next < 4096) { d[cur << 8 | v] = next++; if (next - 1 == (1 << w) && w < 12) w++; } else { put(256); d.clear(); next = 258; w = 9; } cur = v; } if (cur >= 0) put(cur); put(257); if (nb) bits.push_back((uint8_t)acc); for (size_t i = 0; i < bits.size(); i += 255) { int n = (int)std::min<size_t>(255, bits.size() - i); o.u8(n); o.raw(&bits[i], n); } o.u8(0); }
    o.u8(0x3B); return o.b;
}
Bytes encodeWebp(const Anim& a) {
    WebPAnimEncoderOptions op; WebPAnimEncoderOptionsInit(&op); WebPAnimEncoder* e = WebPAnimEncoderNew(a.w(), a.h(), &op); WebPConfig c; WebPConfigInit(&c); c.lossless = 1; c.quality = 50; c.method = 2; int t = 0; Bytes r; bool ok = e != nullptr;
    for (auto& f : a.frames) { if (!ok) break; WebPPicture p; WebPPictureInit(&p); p.width = a.w(); p.height = a.h(); p.use_argb = 1; ok = WebPPictureImportRGBA(&p, f.img.px.data(), a.w() * 4) && WebPAnimEncoderAdd(e, &p, t, &c); WebPPictureFree(&p); t += f.ms; }
    WebPData d; WebPDataInit(&d); if (ok && WebPAnimEncoderAdd(e, nullptr, t, nullptr) && WebPAnimEncoderAssemble(e, &d)) r.assign(d.bytes, d.bytes + d.size); WebPDataClear(&d); if (e) WebPAnimEncoderDelete(e); return r;
}
Image spriteSheet(const Anim& a, int cols) { int n = (int)a.frames.size(); cols = std::max(1, std::min(cols, n)); Image o(cols * a.w(), (n + cols - 1) / cols * a.h()); for (int i = 0; i < n; i++) over(o, a.frames[i].img, i % cols * a.w(), i / cols * a.h(), false); return o; }
std::vector<Image> sliceSheet(const Image& s, int c, int r) { std::vector<Image> v; if (c < 1 || r < 1 || c > s.w || r > s.h || c * r > MAX_FRAMES) return v; int w = s.w / c, h = s.h / r; for (int j = 0; j < r; j++) for (int i = 0; i < c; i++) v.push_back(cropped(s, i * w, j * h, w, h)); return v; }

// ---- .acecursor: an uncompressed ZIP holding manifest.json and PNG frames, nothing else ----
namespace { struct ZipOut { Out o, dir; int n = 0; void add(const std::string& name, const Bytes& d) { uint32_t off = (uint32_t)o.b.size(), c = crc(d.data(), d.size()); auto head = [&](Out& x) { x.l16(20); x.l16(0); x.l16(0); x.l16(0); x.l16(0x21); x.l32(c); x.l32((uint32_t)d.size()); x.l32((uint32_t)d.size()); x.l16((int)name.size()); x.l16(0); }; o.l32(0x04034b50); head(o); o.raw(name.data(), name.size()); o.raw(d.data(), d.size()); dir.l32(0x02014b50); dir.l16(20); head(dir); dir.l16(0); dir.l16(0); dir.l16(0); dir.l32(0); dir.l32(off); dir.raw(name.data(), name.size()); n++; } Bytes done() { uint32_t off = (uint32_t)o.b.size(); o.raw(dir.b.data(), dir.b.size()); o.l32(0x06054b50); o.l16(0); o.l16(0); o.l16(n); o.l16(n); o.l32((uint32_t)dir.b.size()); o.l32(off); o.l16(0); return std::move(o.b); } }; }
Bytes encodePack(const CursorPack& p) {
    using J = nlohmann::json; J m; m["format"] = "acecursor-pack"; m["formatVersion"] = 1; m["name"] = p.name; m["author"] = p.author; m["packVersion"] = p.version; if (!p.basedOn.empty()) m["basedOn"] = p.basedOn; for (auto& [k, v] : p.settings) m["settings"][k] = v; ZipOut z; J roles = J::object(); std::vector<std::pair<std::string, Bytes>> files;
    for (auto& [r, a] : p.roles) { if (a.empty()) continue; J x; x["width"] = a.w(); x["height"] = a.h(); x["hotspot"] = {a.hotX, a.hotY}; for (size_t i = 0; i < a.frames.size(); i++) { std::string f = std::string("frames/") + RID[r] + "-" + std::to_string(i) + ".png"; x["frames"].push_back({{"file", f}, {"ms", a.frames[i].ms}}); files.push_back({f, encodePng(a.frames[i].img)}); } roles[RID[r]] = x; }
    m["roles"] = roles; std::string s = m.dump(2, ' ', false, J::error_handler_t::replace); z.add("manifest.json", Bytes(s.begin(), s.end())); for (auto& [n, b] : files) z.add(n, b); return z.done();
}
bool decodePack(const Bytes& in, CursorPack& out, std::string& err) {
    out = {}; std::map<std::string, std::pair<size_t, size_t>> f; size_t at = 0; if (in.size() > MAX_FILE) { err = "That pack is over 64 MB."; return false; }
    while (at + 30 <= in.size() && le32(&in[at]) == 0x04034b50) { int fl = le16(&in[at + 6]), me = le16(&in[at + 8]); uint32_t c = le32(&in[at + 14]), cs = le32(&in[at + 18]), us = le32(&in[at + 22]); size_t nl = le16(&in[at + 26]), xl = le16(&in[at + 28]), d = at + 30 + nl + xl; if (d > in.size() || cs > in.size() - d) { err = "That pack is cut short."; return false; } std::string n((const char*)&in[at + 30], nl); if (me || fl & 9 || cs != us) { err = "That pack is compressed or encrypted, which the format doesn't allow."; return false; }
        bool good = n == "manifest.json" || (n.rfind("frames/", 0) == 0 && n.size() > 11 && n.size() < 80 && n.substr(n.size() - 4) == ".png" && n.find("..") == std::string::npos && n.find('\\') == std::string::npos && n.find('/', 7) == std::string::npos); if (!good) { err = "That pack contains a file that isn't artwork, so it was refused."; return false; } if (crc(&in[d], cs) != c) { err = "That pack is damaged."; return false; } f[n] = {d, cs}; at = d + cs; if (f.size() > MAX_FRAMES * 4) { err = "That pack has too many files."; return false; } }
    auto it = f.find("manifest.json"); if (it == f.end() || it->second.second > 1 << 20) { err = "That isn't an AceCursor pack."; return false; }
    try { auto m = nlohmann::json::parse(in.begin() + it->second.first, in.begin() + it->second.first + it->second.second); if (m.at("format") != "acecursor-pack") throw 1; if (m.at("formatVersion").get<int>() > 1) { err = "That pack was made by a newer version of AceCursor."; return false; } out.name = m.value("name", "Untitled").substr(0, 80); out.author = m.value("author", "").substr(0, 80); out.basedOn = m.value("basedOn", "").substr(0, 60); out.version = m.value("packVersion", 1); if (m.contains("settings")) for (auto& [k, v] : m["settings"].items()) if (v.is_number() && out.settings.size() < 64) out.settings[k.substr(0, 40)] = v.get<float>(); size_t total = 0;
        for (auto& [k, x] : m.at("roles").items()) { int r = -1; for (int i = 0; i < ROLE_COUNT; i++) if (k == RID[i]) r = i; if (r < 0) continue; Anim a; for (auto& q : x.at("frames")) { auto g = f.find(q.at("file").get<std::string>()); if (g == f.end()) throw 2; Image im; if (!decodeStill(&in[g->second.first], g->second.second, im)) throw 3; total += im.px.size() / 4; if (total > MAX_PIXELS || a.frames.size() >= MAX_FRAMES) throw 4; if (!a.empty() && (im.w != a.w() || im.h != a.h())) throw 5; a.frames.push_back({std::move(im), std::clamp(q.value("ms", 100), 10, 10000)}); } if (a.empty()) continue; a.hotX = std::clamp(x.at("hotspot").at(0).get<int>(), 0, a.w() - 1); a.hotY = std::clamp(x.at("hotspot").at(1).get<int>(), 0, a.h() - 1); out.roles[r] = std::move(a); }
        if (out.roles.empty()) throw 6; } catch (...) { if (err.empty()) err = "That pack's contents don't match its description."; return false; } return true;
}
static std::filesystem::path P(const std::string& s) { return std::filesystem::path(std::u8string(s.begin(), s.end())); }
bool readFile(const std::string& path, Bytes& out) {
    std::error_code ec; auto n = std::filesystem::file_size(P(path), ec); if (ec || n > MAX_FILE) return false;
#ifdef _WIN32
    FILE* f = _wfopen(P(path).c_str(), L"rb");
#else
    FILE* f = fopen(path.c_str(), "rb");
#endif
    if (!f) return false; out.resize(n); bool ok = n == 0 || fread(out.data(), 1, n, f) == n; fclose(f); return ok;
}
bool writeFileAtomic(const std::string& path, const Bytes& d) {
    std::error_code ec; auto dst = P(path), tmp = P(path + ".tmp"); if (dst.has_parent_path()) std::filesystem::create_directories(dst.parent_path(), ec);
#ifdef _WIN32
    FILE* f = _wfopen(tmp.c_str(), L"wb");
#else
    FILE* f = fopen(tmp.c_str(), "wb");
#endif
    if (!f) return false; bool ok = d.empty() || fwrite(d.data(), 1, d.size(), f) == d.size(); ok = fclose(f) == 0 && ok; if (ok) { std::filesystem::rename(tmp, dst, ec); ok = !ec; } if (!ok) std::filesystem::remove(tmp, ec); return ok;
}
}  // namespace ace
