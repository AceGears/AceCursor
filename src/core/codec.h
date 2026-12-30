// Image, cursor and package formats. Every decoder treats its input as hostile.
#pragma once
#include "gfx.h"
#include <map>
#include <memory>
#include <string>

namespace ace {
using Bytes = std::vector<uint8_t>;
struct Image {                       // straight (non-premultiplied) RGBA
    int w = 0, h = 0; std::vector<uint8_t> px;
    Image() = default; Image(int w, int h) : w(w), h(h), px((size_t)w * h * 4) {}
    uint8_t* at(int x, int y) { return &px[((size_t)y * w + x) * 4]; }
    const uint8_t* at(int x, int y) const { return &px[((size_t)y * w + x) * 4]; }
};
struct Frame { Image img; int ms = 100; };
struct Anim { std::vector<Frame> frames; int hotX = 0, hotY = 0; bool empty() const { return frames.empty(); } int w() const { return empty() ? 0 : frames[0].img.w; } int h() const { return empty() ? 0 : frames[0].img.h; } };

enum class Role { Normal, Help, Working, Busy, Precision, Text, Pen, Unavailable, SizeNS, SizeWE, SizeNWSE, SizeNESW, Move, Link, Alternate, Location, Person, Count };
constexpr int ROLE_COUNT = (int)Role::Count;
const char* roleId(Role r); const char* roleName(Role r);

struct CursorPack { std::string name = "Untitled", author, basedOn; int version = 1; std::map<int, Anim> roles; std::map<std::string, float> settings; };

constexpr int MAX_DIM = 2048, MAX_FRAMES = 600; constexpr size_t MAX_PIXELS = 48u << 20, MAX_FILE = 64u << 20;

// Returns false and sets `err` to a sentence for the user.
bool decodeAny(const Bytes& in, Anim& out, std::string& err);
Image fromSurface(const Surface& s); void toSurface(const Image& i, Surface& s);
Image resized(const Image& i, int w, int h);
Image cropped(const Image& i, int x, int y, int w, int h);

Bytes encodePng(const Image& i);
Bytes encodeCur(const std::vector<Image>& sizes, float hotX, float hotY);   // hotspot 0..1
Bytes encodeAni(const Anim& a, const std::vector<int>& sizes);
Bytes encodeGif(const Anim& a);
Bytes encodeApng(const Anim& a);
Bytes encodeWebp(const Anim& a);
Image spriteSheet(const Anim& a, int columns);
std::vector<Image> sliceSheet(const Image& s, int cols, int rows);

Bytes encodePack(const CursorPack& p);
bool decodePack(const Bytes& in, CursorPack& out, std::string& err);

bool readFile(const std::string& path, Bytes& out);
bool writeFileAtomic(const std::string& path, const Bytes& data);
}  // namespace ace
