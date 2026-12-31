// The character rig: a small 3D skeleton drawn as shaded vector art, so one
// character stays consistent at every heading, size and blend between poses.
#pragma once
#include "gfx.h"
#include <array>

namespace ace {
struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1 / l) : V3{0, 0, 1}; }

// Camera elevation. Ground distances along screen-y are foreshortened by this.
constexpr float CAM_SIN = 0.45f;
constexpr float CAM_COS = 0.893f;

// Every member is a float so poses can be blended component-wise.
// Local axes: f = forward, s = side (+ is the character's right), z = up.
struct Pose {
    float hipF = -17, hipZ = 26, chestF = 15, chestZ = 26.5f, arch = 0;
    float curl = 0;       // total horizontal bend of the spine, radians
    float roll = 0;       // roll about the spine (lying on side/back)
    float lift = 0;       // whole body off the ground
    float squash = 0;     // breathing / landing volume change
    float headF = 10, headS = 0, headZ = 15.5f;
    float headYaw = 0, headPitch = 0, headRoll = 0;
    // Paws: 0 front-left, 1 front-right, 2 hind-left, 3 hind-right.
    float paw[4][3] = {{16, -4.2f, 0}, {16, 4.2f, 0}, {-18.5f, -4.8f, 0}, {-18.5f, 4.8f, 0}};
    float tailPitch = 0.7f, tailYaw = 0, tailCurl = 0.28f, tailBend = 0, tailWave = 0.10f, tailPhase = 0;
    float earL = 0, earR = 0;             // + = rotated back / flattened
    float lidL = 0, lidR = 0;             // 0 open, 1 closed
    float pupil = 0.55f, lookX = 0, lookY = 0;
    float mouth = 0, tongue = 0, brow = 0;
};
constexpr int POSE_FLOATS = sizeof(Pose) / sizeof(float);
Pose blend(const Pose& a, const Pose& b, float t);

enum class Ear { Pointed, Folded, Round, Floppy, Long, Large };
enum class Tail { Slim, Plush, Curled, Stub, Bushy };
enum class Pattern { Solid, Tabby, Calico, Tuxedo, Pointed, Bicolor, Neon, RedPanda, Mask, Saddle };

struct Species {
    const char* id; const char* name; const char* personality;
    Color fur, belly, dark, stripe, patch, ear, nose, eye, outline;
    Pattern pattern = Pattern::Solid;
    Ear ears = Ear::Pointed; Tail tail = Tail::Slim;
    float headSize = 1, bodyLen = 1, bodyFat = 1, legLen = 1, snout = 0, cheeks = 1, eyeSize = 1, fluff = 0;
    bool isCat = true;
    float energy = 1;     // scales speed and how often idle play is chosen
    // Drawn from finished 2D frames (sprite.cpp) instead of the vector rig. The coat values recolor the fur.
    bool sprite = false; float coatHue = 0, coatSat = 1, coatVal = 1;
};
const std::vector<Species>& allSpecies();
int speciesIndex(const std::string& id);

struct DrawStyle {
    Grade grade;
    float outline = 1;          // thickness multiplier, 0 = none
    Color outlineColor{0, 0, 0, 0};  // alpha 0 = use the species outline
    float glow = 0;
    Color glowColor = Color::hex(0x6fe7ff);
    float shadow = 1;
    float opacity = 1;
};
// Draws at `ground` (point between the paws). heading: 0 = right, +pi/2 = toward viewer.
// Which frame of a sprite character to show. With clipB set, the two frames are cross-faded by `mix`.
enum SpriteClip { ClipWalk, ClipSit, ClipSleep, ClipSwat };
struct SpriteView { int clip = ClipWalk; float frame = 0; int clipB = -1; float frameB = 0, mix = 0; float face = 1, lift = 0; };
SpriteView spriteStill(const Pose& p, float heading);   // a reasonable frame when only a pose is known
int spriteFrames(int clip);
void drawSprite(plutovg_canvas_t* cv, const Species& sp, const SpriteView& v, V2 ground, float scale, const DrawStyle& st);
void drawCharacter(plutovg_canvas_t* cv, const Species& sp, const Pose& p, float heading,
                   V2 ground, float scale, const DrawStyle& st, const SpriteView* view = nullptr);
// Position of a paw / the nose relative to the ground point, for hotspot attachment and tests.
V2 pawPosition(const Species& sp, const Pose& p, float heading, int paw, float scale);
}  // namespace ace
