// What a character decides to do and how it moves. Pure logic: no OS calls.
#pragma once
#include "rig.h"
#include <random>
#include <string>

namespace ace {
enum class Mode { Static, Animated, Character, Companion };

struct Motion {                 // user-tunable movement settings
    float followDistance = 54;  // px from the pointer
    float speed = 1;            // top speed multiplier
    float reaction = 1;         // how quickly it notices and accelerates
    float smoothing = 1;        // turning smoothness
    float animSpeed = 1;
    float intensity = 1;        // size of secondary motion
    float idleFrequency = 1;    // how often idle play happens
    float interaction = 1;      // chance of reacting to clicks and scrolls
    float sitAfter = 4, lieAfter = 16, sleepAfter = 38;  // seconds of stillness
    float size = 1;
    V2 offset{0, 0};
    bool wakeStretch = true;
    bool reducedMotion = false;
};

struct Pointer {                // sampled once per frame by the platform layer
    V2 pos;
    bool left = false, right = false, middle = false;
    int leftDown = 0, rightDown = 0, middleDown = 0, doubleClick = 0;  // edges since last frame
    float wheel = 0;            // + = up
};

enum class Act {
    Stand, Move, Brake, Sit, Lie, Sleep, Wake,
    SwatL, SwatR, Pounce, Tilt, LookUp, LookDown, Hold, Drag, Recover,
    Lick, FaceWash, Yawn, Stretch, Scratch, LookAround, Hop, ChaseTail, RollOver, Curious
};
const char* actName(Act a);

class Character {
public:
    explicit Character(uint32_t seed = 1) : rng_(seed) {}
    void setSpecies(int i) { species_ = i; }
    int species() const { return species_; }
    void teleport(V2 p) { pos_ = p; vel_ = {}; started_ = true; }
    void update(float dt, const Pointer& ptr, const Motion& m, Mode mode);
    void draw(plutovg_canvas_t* c, V2 originOnScreen, float dpi, const DrawStyle& st) const;
    void drawAt(plutovg_canvas_t* c, V2 ground, float scale, const DrawStyle& st) const;
    void play(Act a) { begin(a); still_ = a == Act::Sleep ? 1e4f : 2; }
    void place(V2 p) { pos_ = p; }      // keep inside a stage without resetting motion

    V2 pos() const { return pos_; }
    V2 vel() const { return vel_; }
    float heading() const { return heading_; }
    Act act() const { return act_; }
    float actTime() const { return t_; }
    float still() const { return still_; }
    const Pose& pose() const { return pose_; }
    // For characters drawn from frames: which frame to show now.
    SpriteView sprite() const;
    // Whether this character has artwork for an action (sprite characters have fewer).
    static bool supports(Act a, const Species& sp);
    float gaitPhase() const { return phase_; }
    float scale() const { return scale_; }
    bool asleep() const { return act_ == Act::Sleep; }
    // Frames per second worth drawing right now; lets the host idle cheaply.
    int suggestedFps(int maxFps) const;
    // Pixel box (relative to pos) that always contains the artwork at this scale.
    static void bounds(float scale, int& left, int& top, int& w, int& h);
    // Sound cue raised by the last update, or "".
    std::string takeCue() { std::string c; c.swap(cue_); return c; }
    // Set by the exporter to sample any action at an exact time.
    static Pose sample(Act a, float t, float speed, float phase, const Species& sp);
    static float duration(Act a);
private:
    void begin(Act a);
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }
    void chooseIdle(const Motion& m);
    std::mt19937 rng_;
    int species_ = 0;
    V2 pos_, vel_, lastPtr_; bool started_ = false, following_ = false;
    float heading_ = PI / 4, turnRate_ = 0, phase_ = 0, speedSm_ = 0, scale_ = 1;
    Act act_ = Act::Stand; float t_ = 0;
    Pose pose_, from_; float blendT_ = 1, blendLen_ = .2f;
    float still_ = 0, nextIdle_ = 3, nextBlink_ = 2, blink_ = 1, nextEar_ = 3, ear_ = 1, clock_ = 0;
    int earSide_ = 0; float blinkLen_ = .16f, holdTime_ = 0, accelLean_ = 0, lookX_ = 0, lookY_ = 0;
    bool dragging_ = false, mirror_ = false; V2 pressPos_; float ptrSpeed_ = 0; std::string cue_;
    Act lastIdle_ = Act::Stand;
    static constexpr int SPRINGS = 10; struct Spring { float x = 0, v = 0; }; Spring spring_[SPRINGS]; bool sprung_ = false, settling_ = false;
    float bout_ = 0, boutT_ = 9, boutLen_ = 1, nextBout_ = 1.5f;
    SpriteView spriteRaw() const;
    float face_ = 1, faceTo_ = 1, fade_ = 1; int lieFrom_ = 0; SpriteView prev_;
};
}  // namespace ace
