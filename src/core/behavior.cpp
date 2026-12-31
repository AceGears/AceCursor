#include "behavior.h"
#include <cstring>
namespace ace {
const char* actName(Act a) {
    static const char* n[] = {"stand", "move", "brake", "sit", "lie", "sleep", "wake", "swat-left", "swat-right", "pounce", "tilt", "look-up", "look-down", "hold", "drag", "recover",
        "lick", "face-wash", "yawn", "stretch", "scratch", "look-around", "hop", "chase-tail", "roll-over", "curious"};
    return n[(int)a];
}
float Character::duration(Act a) {
    switch (a) {
        case Act::Brake: return .38f; case Act::Wake: return 2.0f; case Act::SwatL: case Act::SwatR: return .46f; case Act::Pounce: return .72f;
        case Act::Tilt: return 1.3f; case Act::LookUp: case Act::LookDown: return .9f; case Act::Recover: return .35f; case Act::Lick: return 3.4f;
        case Act::FaceWash: return 3.6f; case Act::Yawn: return 1.9f; case Act::Stretch: return 2.4f; case Act::Scratch: return 1.8f; case Act::LookAround: return 3.2f;
        case Act::Hop: return .8f; case Act::ChaseTail: return 2.6f; case Act::RollOver: return 3.2f; case Act::Curious: return 1.8f; default: return 1e9f;
    }
}
namespace {
// Eased pulse: rises a..b, holds, falls c..d.
float env(float t, float a, float b, float c, float d) { return smooth((t - a) / (b - a)) * (1 - smooth((t - c) / (d - c))); }

Pose sitPose() {
    Pose p; p.hipF = -9; p.hipZ = 8.3f; p.chestF = 6; p.chestZ = 27.5f; p.headF = 7.5f; p.headZ = 15.5f; p.arch = -1.5f;
    float w[4][3] = {{11.5f, -3.4f, 0}, {11.5f, 3.4f, 0}, {0, -7.5f, 0}, {0, 7.5f, 0}}; memcpy(p.paw, w, sizeof w);
    p.tailPitch = -.35f; p.tailCurl = .05f; p.tailBend = .30f; p.tailYaw = .5f; p.tailWave = .07f; return p;
}
Pose liePose() {
    Pose p; p.hipF = -14; p.hipZ = 7.9f; p.chestF = 13; p.chestZ = 9.4f; p.headF = 10; p.headZ = 14.5f;
    float w[4][3] = {{29, -4, 0}, {28, 4, 0}, {-5, -9, 0}, {-5, 9, 0}}; memcpy(p.paw, w, sizeof w);
    p.tailPitch = -.2f; p.tailCurl = .03f; p.tailBend = .22f; p.tailYaw = .35f; p.lidL = p.lidR = .35f; return p;
}
Pose sleepPose() {
    Pose p; p.hipF = -14; p.hipZ = 8.0f; p.chestF = 12; p.chestZ = 8.0f; p.curl = 1.75f; p.headF = 10.5f; p.headS = 1.5f; p.headZ = 3.6f; p.headYaw = .10f; p.headPitch = -.06f; p.headRoll = .22f;
    float w[4][3] = {{17, 4, 0}, {16, 9, 0}, {-7, 9, 0}, {-3, 11, 0}}; memcpy(p.paw, w, sizeof w);
    p.tailPitch = -.25f; p.tailCurl = 0; p.tailYaw = -.35f; p.tailBend = -.27f; p.tailWave = .02f; p.lidL = p.lidR = 1; p.earL = p.earR = .12f; return p;
}
// Swap left and right, so one-sided actions can always face the viewer.
Pose mirrored(Pose p) {
    for (int i = 0; i < 4; i += 2) for (int k = 0; k < 3; k++) std::swap(p.paw[i][k], p.paw[i + 1][k]);
    for (int i = 0; i < 4; i++) p.paw[i][1] *= -1;
    std::swap(p.earL, p.earR); std::swap(p.lidL, p.lidR);
    for (float* f : {&p.curl, &p.roll, &p.headS, &p.headYaw, &p.headRoll, &p.tailYaw, &p.tailBend, &p.lookX}) *f *= -1;
    return p;
}
bool oneSided(Act a) {
    switch (a) { case Act::Sleep: case Act::Lie: case Act::Sit: case Act::SwatL: case Act::SwatR: case Act::Hold: case Act::Scratch: case Act::RollOver: case Act::FaceWash: case Act::Lick: case Act::ChaseTail: case Act::Yawn: case Act::Wake: case Act::LookAround: return true; default: return false; }
}

// Feet are driven by distance travelled, so a planted paw moves backwards under the
// body at exactly the body's speed: no sliding, at any speed or frame rate.
struct Gait { float stride, duty, lift, off[4]; };
Gait gaitFor(float sp) {   // sp: 0 walk, 1 trot, 2 run
    static const Gait walk{17, .66f, 4.6f, {.25f, .75f, .0f, .5f}}, trot{24, .52f, 6.5f, {.0f, .5f, .5f, .0f}}, run{34, .36f, 9.f, {.52f, .62f, .0f, .1f}};
    Gait g; const Gait &a = sp < 1 ? walk : trot, &b = sp < 1 ? trot : run; float t = smooth(sp < 1 ? sp : sp - 1);
    g.stride = lerp(a.stride, b.stride, t); g.duty = lerp(a.duty, b.duty, t); g.lift = lerp(a.lift, b.lift, t);
    for (int i = 0; i < 4; i++) { float d = b.off[i] - a.off[i]; d -= std::round(d); g.off[i] = a.off[i] + d * t; }
    return g;
}
Pose gaitPose(float phase, float sp, const Species& s) {
    float amp = smooth(clampf(sp / .22f, 0, 1));   // steps grow from nothing as the cat sets off, and shrink as it stops
    Pose p; Gait g = gaitFor(sp); float leg = lerp(1, s.legLen, .7f), run = clampf(sp - 1, 0, 1), T = 2 * PI * phase;
    for (int i = 0; i < 4; i++) {
        float u = phase + g.off[i]; u -= std::floor(u); float L = g.stride * leg * amp, home = i < 2 ? 16 + run * 2 : -18.5f - run * 1;
        if (u < g.duty) { p.paw[i][0] = home + L * (.5f - u / g.duty); p.paw[i][2] = 0; }
        else { float v = (u - g.duty) / (1 - g.duty); p.paw[i][0] = home + L * (-.5f + smooth(v)); p.paw[i][2] = sinf(v * PI) * g.lift * leg * amp; }
        p.paw[i][1] *= lerp(1, .82f, clampf(sp, 0, 1));
    }
    float two = sinf(2 * T) * amp, one = sinf(T) * amp;
    p.hipZ += -two * lerp(.7f, 1.3f, clampf(sp, 0, 1)) + run * sinf(T + 2.6f) * 2.2f; p.chestZ += two * .6f - run * 1.4f + run * sinf(T - .6f) * 2.4f;
    p.arch = run * cosf(T) * 3.2f; p.hipF += run * cosf(T) * 1.8f; p.chestF -= run * cosf(T) * 1.2f;
    p.lift = run * std::max(0.f, sinf(T + 1.2f)) * 2.6f;
    p.headZ += -two * .7f - run * 1.2f; p.headF += run * 2.2f; p.headPitch = -.04f - run * .05f + two * .03f; p.headYaw = one * .04f * (1 - run);
    p.curl = one * .10f * (1 - run); p.roll = one * .045f * (1 - run); p.headRoll = -one * .04f * (1 - run); p.tailPitch = lerp(.95f, .28f, run); p.tailCurl = lerp(.24f, .06f, run); p.tailWave = lerp(.20f, .14f, run); p.tailPhase = T;
    p.earL = p.earR = run * .30f + two * .04f; p.pupil = .5f + run * .2f; return p;
}
}  // namespace

Pose Character::sample(Act a, float t, float speed, float phase, const Species& sp) {
    Pose p; float D = duration(a), n = D < 1e8f ? clampf(t / D, 0, 1) : 0;
    float breath = sinf(t * 2 * PI / 3.1f);
    auto breathe = [&](Pose& q, float k) { q.squash += breath * .5f * k; q.chestZ += breath * .35f * k; q.headZ += sinf(t * 2 * PI / 3.1f - .5f) * .4f * k; q.tailPhase = t * 1.7f; };
    switch (a) {
        case Act::Stand: breathe(p, 1); p.tailWave = .16f; break;
        case Act::Move: return gaitPose(phase, speed, sp);
        case Act::Brake: { float k = env(n, 0, .25f, .5f, 1); p.chestZ -= 4 * k; p.hipZ -= 5.5f * k; p.hipF -= 1.5f * k; for (int i = 0; i < 2; i++) p.paw[i][0] += 7.5f * k; p.paw[2][0] += 5 * k; p.paw[3][0] += 3 * k; p.headZ -= 1 * k; p.headPitch = .10f * k; p.earL = p.earR = -.12f * k; p.tailPitch = .7f + .7f * k; break; }
        case Act::Sit: p = sitPose(); breathe(p, .9f); break;
        case Act::Lie: p = liePose(); breathe(p, .8f); break;
        case Act::Sleep: { p = sleepPose(); float b = sinf(t * 2 * PI / 4.4f); p.squash = b * .75f; p.chestZ += b * .5f; p.headZ += b * .35f; p.tailPhase = t * .5f; p.earR += env(fmodf(t, 9), 6, 6.1f, 6.15f, 6.4f) * .5f; break; }
        case Act::Wake: { // lifts head, then a long play-bow stretch
            Pose lie = liePose(); lie.lidL = lie.lidR = lerp(.9f, .3f, smooth(n * 3)); Pose bow; bow.hipZ = 25; bow.chestZ = 11.5f; bow.chestF = 13; bow.headZ = 12.5f; bow.headPitch = .24f; bow.paw[0][0] = 30; bow.paw[1][0] = 29; bow.tailPitch = 1.15f; bow.lidL = bow.lidR = 1; bow.earL = bow.earR = .3f; bow.mouth = .55f * env(n, .42f, .54f, .66f, .78f);
            p = blend(lie, bow, env(n, .22f, .45f, .74f, 1)); if (n > .74f) p = blend(bow, Pose{}, smooth((n - .74f) / .26f)); break; }
        case Act::SwatL: case Act::SwatR: { int i = a == Act::SwatL ? 1 : 0; float s = i ? 1 : -1; float up = env(n, 0, .24f, .62f, 1), hit = smooth((n - .20f) / .22f) * (1 - smooth((n - .60f) / .4f));
            p.paw[i][0] = lerp(16, 27, up) + hit * 6; p.paw[i][1] = s * lerp(6, 9.5f, up) - s * hit * 13; p.paw[i][2] = up * 21 - hit * 9; p.chestZ += up * 2.5f; p.hipZ -= up * 3; p.chestF -= up * .5f; p.headRoll = s * -.13f * up; p.headYaw = s * -.18f * hit; p.headPitch = -.12f * hit; p.pupil = .55f + .4f * up; p.earL = p.earR = -.10f * up; p.tailPitch = .9f; p.tailWave = .34f; p.tailPhase = t * 11; p.curl = s * -.25f * hit; break; }
        case Act::Pounce: { float up = env(n, .10f, .34f, .52f, .82f), cr = env(n, 0, .12f, .16f, .34f); p.hipZ -= cr * 5 + up * 6; p.chestZ += up * 9 - cr * 5; p.chestF -= up * 5; p.hipF += up * 1.5f; float hit = env(n, .34f, .48f, .56f, .85f); for (int i = 0; i < 2; i++) { float s = i ? 1 : -1; p.paw[i][0] = 13 + up * 12 + hit * 5; p.paw[i][1] = s * (6 + up * 3 - hit * 5); p.paw[i][2] = up * 25 - hit * 12; } p.headZ += up * .5f; p.pupil = .55f + .45f * up; p.tailPitch = 1.1f; p.tailWave = .4f; p.tailPhase = t * 12; p.mouth = up * .3f; p.lift = env(n, .18f, .32f, .36f, .6f) * 4; break; }
        case Act::Tilt: case Act::Curious: { float k = env(n, 0, .2f, .75f, 1), s = a == Act::Tilt ? 1 : -1; breathe(p, 1); p.headRoll = .42f * k * s; p.headYaw = .10f * k * s; p.headPitch = .06f * k; p.headF += 1.5f * k; p.pupil = .55f + .35f * k; p.earL = -.1f * k; p.earR = .22f * k; if (a == Act::Curious) { p.paw[0][2] = 5 * k; p.paw[0][0] += 2 * k; } break; }
        case Act::LookUp: { float k = env(n, 0, .25f, .65f, 1); breathe(p, 1); p.headPitch = .46f * k; p.headZ += 1.6f * k; p.lookY = k; p.pupil = .7f; break; }
        case Act::LookDown: { float k = env(n, 0, .25f, .65f, 1); breathe(p, 1); p.headPitch = -.42f * k; p.headZ -= 4 * k; p.headF += 2.5f * k; p.lookY = -k; break; }
        case Act::Hold: { p.paw[1][0] = 27 + sinf(t * 5) * .5f; p.paw[1][1] = 1.5f; p.paw[1][2] = 15 + sinf(t * 3.1f) * .6f; p.chestZ += 1.5f; p.hipZ -= 2.5f; p.headPitch = -.05f; p.headRoll = -.08f; p.pupil = .9f; p.tailWave = .28f; p.tailPhase = t * 6; p.squash = breath * .3f; break; }
        case Act::Drag: { float w = sinf(t * 9); p.chestZ -= 5; p.hipZ -= 3 - w * .4f; p.hipF -= 3; p.chestF += 1; for (int i = 0; i < 2; i++) { p.paw[i][0] = 27; p.paw[i][1] = (i ? 1 : -1) * 4.2f; p.paw[i][2] = 5; } p.paw[2][0] = -11 + w * 1.4f; p.paw[3][0] = -11 - w * 1.4f; p.headPitch = .02f; p.headF += 1; p.earL = p.earR = .55f; p.brow = .7f; p.pupil = .85f; p.tailPitch = 1.05f; p.tailWave = .25f; p.tailPhase = t * 10; p.lidL = p.lidR = .12f; break; }
        case Act::Recover: { float k = env(n, 0, .2f, .3f, 1); p.hipZ -= 2.5f * k; p.chestZ -= 1.5f * k; p.squash = .6f * k; p.headPitch = -.06f * k; break; }
        case Act::Lick: { p = sitPose(); float k = env(n, 0, .15f, .85f, 1), l = .5f + .5f * sinf(t * 7.5f); p.paw[1][0] = lerp(11.5f, 17.5f, k); p.paw[1][1] = lerp(4.6f, 1.5f, k); p.paw[1][2] = 24.5f * k + l * 1.0f * k; p.headPitch = -(.28f + .10f * l) * k; p.headF += 1.5f * k; p.headZ -= (1.5f + l * 1.0f) * k; p.tongue = k * smooth(l * 1.3f); p.lidL = p.lidR = .55f * k; break; }
        case Act::FaceWash: { p = sitPose(); float k = env(n, 0, .14f, .86f, 1), l = sinf(t * 6.2f); p.paw[1][0] = lerp(9, 17 + l * 1.5f, k); p.paw[1][1] = lerp(4.6f, 7.5f, k); p.paw[1][2] = (31 + l * 5.5f) * k; p.headRoll = (.24f + l * .10f) * k; p.headPitch = (-.14f - l * .07f) * k; p.lidR = k; p.lidL = .6f * k; p.earR = k * (.3f + .3f * std::max(0.f, l)); break; }
        case Act::Yawn: { p = sitPose(); float k = env(n, .08f, .42f, .60f, .9f); p.headPitch = .34f * k; p.headZ += 1 * k; p.mouth = 1.0f * k; p.tongue = 0; p.lidL = p.lidR = clampf(k * 1.4f, 0, 1); p.earL = p.earR = .42f * k; p.squash = .5f * k; break; }
        case Act::Stretch: { float k = env(n, 0, .28f, .52f, .72f), h = env(n, .58f, .76f, .84f, 1); p.hipZ += 2.8f * k; p.chestZ -= 12 * k; p.chestF += 2 * k; p.paw[0][0] += 17 * k; p.paw[1][0] += 16 * k; p.headZ -= 2.5f * k; p.headPitch = .26f * k + .12f * h; p.tailPitch = .7f + .55f * k; p.lidL = p.lidR = std::max(k, h * .8f); p.earL = p.earR = .28f * k; p.paw[2][0] -= 9 * h; p.paw[2][2] = 3 * h; p.chestZ += 2 * h; p.chestF += 2 * h; break; }
        case Act::Scratch: { p = sitPose(); float k = env(n, 0, .16f, .84f, 1), l = sinf(t * 34); p.paw[3][0] = lerp(2, 13, k) + l * 1.6f * k; p.paw[3][1] = lerp(10.5f, 14, k); p.paw[3][2] = (30 + l * 2.4f) * k; p.headRoll = .46f * k + l * .02f * k; p.headPitch = -.08f * k; p.headS = 2.5f * k; p.lidR = k; p.lidL = .7f * k; p.earR = .5f * k; p.roll = -.10f * k; break; }
        case Act::LookAround: { p = sitPose(); breathe(p, 1); float y = env(n, .02f, .18f, .36f, .50f) * -.75f + env(n, .46f, .62f, .80f, .97f) * .75f; p.headYaw = y; p.lookX = y * .8f; p.headZ += .6f; p.pupil = .65f; break; }
        case Act::Hop: { float cr = env(n, 0, .16f, .20f, .32f), up = n > .24f && n < .74f ? sinf((n - .24f) / .5f * PI) : 0, ld = env(n, .70f, .78f, .82f, 1); p.lift = up * 15; p.hipZ -= 5.5f * cr + 4.5f * ld; p.chestZ -= 4.5f * cr + 5 * ld; for (int i = 0; i < 4; i++) { p.paw[i][2] = up * 4; p.paw[i][0] += (i < 2 ? 2.5f : -3) * up; } p.squash = .5f * (cr + ld); p.arch = up * 2.5f; p.tailPitch = .7f + up * .6f; p.earL = p.earR = -.15f * up + .35f * ld; p.pupil = .9f; break; }
        case Act::ChaseTail: { p = gaitPose(t * 2.1f, .8f, sp); float k = env(n, 0, .12f, .88f, 1); p.curl = 1.5f * k; p.headYaw = .75f * k; p.headPitch = -.15f * k; p.headZ -= 3 * k; p.tailYaw = -.8f * k; p.tailPitch = .18f; p.tailCurl = .02f; p.tailBend = -.24f * k; p.tailWave = .3f; p.tailPhase = t * 14; p.pupil = .95f; break; }
        case Act::RollOver: { Pose l = liePose(); l.lidL = l.lidR = .2f; float r = smooth(n / .30f) - smooth((n - .70f) / .30f), w = sinf(t * 6.5f); Pose u = l; u.hipZ = 8; u.chestZ = 8; for (int i = 0; i < 4; i++) { u.paw[i][0] = i < 2 ? 11 + (i ? w : -w) * 2 : -8 + (i == 2 ? w : -w) * 1.5f; u.paw[i][1] = (i % 2 ? 1 : -1) * 6.f; u.paw[i][2] = i < 2 ? -4 + (i ? w : -w) * 2 : -2; } u.headZ = 6; u.headF = 13; u.headPitch = -.1f; u.lidL = u.lidR = .5f; u.pupil = .8f; u.tailBend = .30f; u.tailYaw = .4f; u.tailPitch = .05f; u.tailCurl = .02f; p = blend(l, u, smooth(r)); p.roll = PI * .86f * smooth(r); p.headRoll = -PI * .62f * smooth(r); break; }
    }
    return p;
}

void Character::begin(Act a) {
    Act was = act_;
    if (allSpecies()[species_].sprite) { prev_ = spriteRaw(); fade_ = 0; lieFrom_ = was == Act::Sit ? 5 : was == Act::Lie || was == Act::Sleep ? 9 : 0; }
    from_ = pose_; blendT_ = 0; act_ = a; t_ = 0;
    switch (a) {
        case Act::SwatL: case Act::SwatR: case Act::Pounce: blendLen_ = .08f; break;
        case Act::Move: blendLen_ = (was == Act::Sit || was == Act::Lie || was == Act::Sleep) ? .46f : .24f; break; case Act::Brake: case Act::Hold: case Act::Drag: case Act::Hop: blendLen_ = .16f; break;
        case Act::Sleep: blendLen_ = 1.5f; break; case Act::Lie: blendLen_ = .9f; break; case Act::Sit: case Act::Lick: case Act::FaceWash: case Act::Yawn: case Act::Scratch: case Act::LookAround: blendLen_ = .45f; break;
        case Act::RollOver: blendLen_ = .5f; break; default: blendLen_ = .34f;
    }
    switch (a) {
        case Act::SwatL: case Act::SwatR: case Act::Pounce: cue_ = "tap"; break; case Act::Sleep: cue_ = "sleep"; break; case Act::Curious: case Act::Tilt: cue_ = "chirp"; break;
        case Act::Yawn: case Act::Wake: cue_ = "meow"; break; case Act::Lie: cue_ = "purr"; break; default: break;
    }
}

void Character::chooseIdle(const Motion& m) {
    const Species& sp = allSpecies()[species_];
    if (sp.sprite) return;      // no artwork for idle play yet: it sits, lies down and sleeps
    struct W { Act a; float w; };
    std::vector<W> c;
    if (act_ == Act::Stand) c = {{Act::Curious, 2}, {Act::Stretch, 1.5f}, {Act::Hop, .8f * sp.energy}, {Act::ChaseTail, .35f * sp.energy}};
    else if (act_ == Act::Sit) c = {{Act::Lick, 3}, {Act::FaceWash, 2.6f}, {Act::LookAround, 3}, {Act::Yawn, 1.3f}, {Act::Scratch, 1.1f}, {Act::Curious, .8f}, {Act::ChaseTail, .25f * sp.energy}, {Act::Hop, .3f * sp.energy}};
    else if (act_ == Act::Lie) c = {{Act::RollOver, 1.6f * sp.energy}, {Act::Yawn, 1.6f}, {Act::Lie, 4}};
    if (c.empty()) return;
    float sum = 0; for (auto& w : c) { if (w.a == lastIdle_ && w.a != Act::Lie) w.w *= .15f; if (m.reducedMotion && (w.a == Act::Hop || w.a == Act::ChaseTail || w.a == Act::RollOver)) w.w = 0; sum += w.w; }
    float r = rnd(0, sum); for (auto& w : c) { r -= w.w; if (r <= 0) { if (w.a != act_) { lastIdle_ = w.a; begin(w.a); } break; } }
}

void Character::update(float dt, const Pointer& ptr, const Motion& m, Mode mode) {
    dt = clampf(dt, 0, .1f); const Species& sp = allSpecies()[species_];
    scale_ = m.size; clock_ += dt; float adt = dt * m.animSpeed;
    if (allSpecies()[species_].sprite) {      // a drawn cat faces left or right, and turns by flipping quickly
        fade_ = std::min(1.f, fade_ + dt / .11f); float c = cosf(heading_); if (std::fabs(c) > .22f) faceTo_ = c > 0 ? 1.f : -1.f;
        face_ = face_ < faceTo_ ? std::min(faceTo_, face_ + dt * 15) : std::max(faceTo_, face_ - dt * 15);
    }
    if (!started_) { teleport(ptr.pos + V2{m.followDistance, m.followDistance * .5f}); lastPtr_ = ptr.pos; }

    V2 pd = ptr.pos - lastPtr_; lastPtr_ = ptr.pos; float pv0 = dt > 0 ? len(pd) / dt : 0;
    ptrSpeed_ = lerp(ptrSpeed_, pv0, approach(14, dt));
    bool pressed = ptr.leftDown || ptr.rightDown || ptr.middleDown || ptr.doubleClick, active = len(pd) > .5f || pressed || ptr.wheel != 0;

    // --- steering ---
    V2 before = pos_; V2 goal = ptr.pos + m.offset; V2 to = goal - pos_; V2 toG{to.x, to.y / CAM_SIN};
    float d = len(to);
    if (mode == Mode::Character) {      // attached: decorative body trails the hotspot very slightly
        goal = goal + V2{17.f * scale_, 40.f * scale_}; V2 k = goal - pos_; float a = approach(26, dt); vel_ = dt > 0 ? k * (a / dt) : V2{}; pos_ = pos_ + k * a; following_ = len(vel_) > 26;
    } else {
        float stop = std::max(8.f, m.followDistance), start = stop * 1.28f + 10;
        bool busy = act_ == Act::Wake || act_ == Act::Pounce;
        if (!following_ && d > start && !busy) {
            if (act_ == Act::Sleep || (act_ == Act::Lie && t_ > 3)) { if (m.wakeStretch) begin(Act::Wake); else following_ = true; } else following_ = true; }
        float want = 0; if (following_) { float rem = d - stop; want = clampf(rem * 2.7f, 0, 640 * m.speed * lerp(.9f, 1.15f, clampf(sp.energy - .5f, 0, 1))); want = std::max(want, 30 * scale_); if (rem < 2) { following_ = false; want = 0; } }
        V2 dir = d > .01f ? to * (1 / d) : V2{}; V2 tv = dir * want; V2 dv = tv - vel_; float acc = (following_ ? 1500 : 2300) * m.reaction * dt, dl = len(dv);
        float prev = len(vel_); vel_ = dl > acc ? vel_ + dv * (acc / dl) : tv; float gain = dt > 0 ? (len(vel_) - prev) / dt : 0;
        accelLean_ = lerp(accelLean_, clampf(gain / 1500, -1, 1), approach(9, dt)); pos_ = pos_ + vel_ * dt;
    }

    // --- heading: shortest way round, rate-limited so turns read as turns ---
    V2 mv = pos_ - before; float ground = std::sqrt(mv.x * mv.x + (mv.y / CAM_SIN) * (mv.y / CAM_SIN)); float gs = dt > 0 ? ground / dt / std::max(.2f, scale_) : 0;
    speedSm_ = lerp(speedSm_, gs, approach(16, dt));
    bool moving = mode == Mode::Character ? speedSm_ > 24 : (following_ || len(vel_) > 14);
    float wantH = heading_; if (moving && ground > .01f) wantH = atan2f(mv.y / CAM_SIN, mv.x);
    else if ((act_ == Act::Stand || act_ == Act::SwatL || act_ == Act::SwatR || act_ == Act::Hold || act_ == Act::Pounce) && d > 6 && still_ < 1.2f) wantH = atan2f(toG.y, toG.x);
    else if (act_ == Act::Stand && still_ > m.sitAfter * .55f) wantH = std::cos(heading_) >= 0 ? .62f : PI - .62f;  // settle three-quarter on to the viewer
    float dh = wrapAngle(wantH - heading_), rate = clampf(dh * (moving ? 7.5f : 5) / std::max(.25f, m.smoothing), -7.5f, 7.5f);
    if (act_ == Act::ChaseTail) rate = 8.5f * env(t_ / duration(act_), 0, .15f, .82f, 1);   // spins on the spot after its tail
    turnRate_ = lerp(turnRate_, rate, approach(11, dt)); heading_ = wrapAngle(heading_ + turnRate_ * dt);

    // --- stillness clock ---
    if (active || moving) still_ = 0; else still_ += dt;

    // --- reactions ---
    t_ += adt; bool interactive = rnd(0, 1) < m.interaction; bool oneShot = t_ < duration(act_) && duration(act_) < 1e8f;
    if (ptr.leftDown) { pressPos_ = ptr.pos; holdTime_ = 0; }
    if (ptr.left) { holdTime_ += dt; if (len(ptr.pos - pressPos_) > 6) dragging_ = true; } else { if (dragging_ || act_ == Act::Hold || act_ == Act::Drag) { if (act_ == Act::Hold || act_ == Act::Drag) begin(Act::Recover); dragging_ = false; } }
    bool sleepy = act_ == Act::Sleep || act_ == Act::Wake;
    if (pressed && act_ == Act::Sleep) begin(m.wakeStretch ? Act::Wake : Act::Stand);
    else if (!sleepy && interactive) {
        if (ptr.doubleClick) begin(Act::Pounce); else if (ptr.leftDown && act_ != Act::Pounce) begin(Act::SwatL); else if (ptr.rightDown) begin(Act::SwatR); else if (ptr.middleDown) begin(Act::Tilt);
        else if (ptr.wheel > 0 && !moving && act_ != Act::LookUp) begin(Act::LookUp); else if (ptr.wheel < 0 && !moving && act_ != Act::LookDown) begin(Act::LookDown);
    }
    bool striking = (act_ == Act::SwatL || act_ == Act::SwatR || act_ == Act::Pounce) && t_ < duration(act_);
    if (!sleepy && !striking && ptr.left && holdTime_ > .28f) { if (dragging_ && act_ != Act::Drag) begin(Act::Drag); else if (!dragging_ && act_ != Act::Hold && act_ != Act::Drag) begin(Act::Hold); }
    bool held = act_ == Act::Hold || act_ == Act::Drag;

    // --- state flow ---
    if (moving && act_ != Act::Move && !striking && !held && act_ != Act::Wake) begin(Act::Move);
    else if (!moving && act_ == Act::Move) begin(speedSm_ > 130 ? Act::Brake : Act::Stand);
    else if (!moving && t_ >= duration(act_)) {
        Act next = Act::Stand; if (act_ == Act::Lick || act_ == Act::FaceWash || act_ == Act::LookAround || act_ == Act::Scratch) next = Act::Sit; if (act_ == Act::Yawn) next = still_ > m.lieAfter ? Act::Lie : Act::Sit; if (act_ == Act::RollOver) next = Act::Lie;
        begin(next); nextIdle_ = clock_ + rnd(2.5f, 7) / std::max(.05f, m.idleFrequency * std::sqrt(sp.energy));
    } else if (!moving && !oneShot && !held) {
        if (act_ == Act::Stand && still_ > m.sitAfter) { begin(Act::Sit); nextIdle_ = clock_ + rnd(2, 5); }
        else if (act_ == Act::Sit && still_ > m.lieAfter) { begin(Act::Lie); nextIdle_ = clock_ + rnd(4, 9); }
        else if (act_ == Act::Lie && still_ > m.sleepAfter) begin(Act::Sleep);
        else if (m.idleFrequency > .01f && still_ > 1.5f && clock_ > nextIdle_) { chooseIdle(m); nextIdle_ = clock_ + rnd(4, 11) / m.idleFrequency; }
    }

    // --- pose ---
    float gait = clampf(speedSm_ < 120 ? speedSm_ / 120 * .55f : .55f + (speedSm_ - 120) / 260, 0, 2);
    Gait g = gaitFor(gait); // The drawn walk covers 40.5 units a cycle (measured from its planted paws); faster travel stretches it.
    phase_ += ground / std::max(.2f, scale_) / (sp.sprite ? lerp(40.5f, 66, clampf(gait / 2, 0, 1)) : g.stride * lerp(1, sp.legLen, .7f) / g.duty); phase_ -= std::floor(phase_);
    Pose p = sample(act_, t_, gait, phase_, sp);
    if (!moving && t_ < dt * 2) mirror_ = std::cos(heading_) < 0;
    if (mirror_ && oneSided(act_)) p = mirrored(p);
    // layered secondary motion
    float I = m.intensity * (m.reducedMotion ? .4f : 1);
    // At rest the tail swishes in bouts with still spells between, as a real cat's does.
    if (clock_ > nextBout_) { boutLen_ = rnd(1.6f, 3.6f); boutT_ = 0; nextBout_ = clock_ + boutLen_ + rnd(2.5f, 8) / std::max(.3f, m.idleFrequency); }
    boutT_ += dt; bout_ = env(boutT_ / boutLen_, 0, .2f, .7f, 1);
    if (act_ == Act::Stand || act_ == Act::Sit || act_ == Act::Lie) p.tailWave *= bout_ * 1.7f;
    p.tailWave *= I; float lean = accelLean_ * I;
    if (act_ == Act::Move) { p.headF += lean * 3; p.chestZ -= std::max(0.f, lean) * 3; p.headPitch -= lean * .10f; p.earL += std::max(0.f, lean) * .3f; p.earR += std::max(0.f, lean) * .3f; p.curl += clampf(turnRate_ * .10f, -.75f, .75f); p.headYaw += clampf(turnRate_ * .05f, -.4f, .4f); p.tailYaw -= clampf(turnRate_ * .07f, -.7f, .7f); p.roll += clampf(turnRate_ * .012f, -.1f, .1f) * clampf(gait, 0, 1); }
    else if (std::fabs(turnRate_) > .5f && !sleepy) { // turning on the spot: step the feet round
        float k = clampf(std::fabs(turnRate_) / 4, 0, 1); for (int i = 0; i < 4; i++) { float s = sinf(clock_ * 15 + (i == 0 || i == 3 ? 0 : PI)); p.paw[i][2] += std::max(0.f, s) * 3 * k; } p.headYaw += clampf(turnRate_ * .07f, -.5f, .5f); p.curl += clampf(turnRate_ * .06f, -.4f, .4f); }
    // gaze follows the pointer
    { float rel = wrapAngle(atan2f(toG.y, toG.x) - heading_); float k = (d > 14 && std::fabs(rel) < 1.9f && !sleepy) ? 1 : 0; lookX_ = lerp(lookX_, k * clampf(rel, -1, 1), approach(9, dt)); lookY_ = lerp(lookY_, k * clampf(-to.y / 160, -.7f, .7f), approach(9, dt));
      if (act_ == Act::Stand || act_ == Act::Sit || act_ == Act::Move || act_ == Act::Hold) { p.headYaw += lookX_ * .5f; p.lookX += lookX_; p.lookY += lookY_; p.headPitch += lookY_ * .16f; } }
    // blinks, sometimes doubled; ear flicks
    if (clock_ > nextBlink_) { blink_ = 0; blinkLen_ = rnd(.13f, .2f); nextBlink_ = clock_ + (rnd(0, 1) < .18f ? .32f : rnd(1.8f, 6.2f)); }
    if (blink_ < 1) { blink_ += adt / blinkLen_; float b = sinf(clampf(blink_, 0, 1) * PI); p.lidL = std::max(p.lidL, b); p.lidR = std::max(p.lidR, b); }
    if (clock_ > nextEar_) { ear_ = 0; earSide_ = rng_() & 1; nextEar_ = clock_ + rnd(2.5f, 9); }
    if (ear_ < 1) { ear_ += adt / .22f; float e = sinf(clampf(ear_, 0, 1) * PI * 2) * .30f * I; (earSide_ ? p.earR : p.earL) += e; }
    blendT_ = std::min(1.f, blendT_ + adt / blendLen_);
    { float e = blendT_ * blendT_ * blendT_ * (blendT_ * (blendT_ * 6 - 15) + 10); pose_ = blendT_ < 1 ? blend(from_, p, e) : p; }   // quintic ease: no jolt at either end
    if (blendT_ < 1) pose_.tailPhase = p.tailPhase;
    // Follow-through: the tail, ears and head are on springs, so they lag behind,
    // overshoot and settle on every start, stop, turn and landing.
    struct F { float Pose::*f; float w, z; };
    static const F fs[SPRINGS] = {{&Pose::tailPitch, 10, .40f}, {&Pose::tailYaw, 8, .34f}, {&Pose::tailBend, 9, .38f}, {&Pose::tailCurl, 11, .45f},
                                  {&Pose::earL, 24, .36f}, {&Pose::earR, 24, .36f}, {&Pose::headRoll, 15, .5f}, {&Pose::squash, 17, .4f},
                                  {&Pose::headYaw, 13, .8f}, {&Pose::headPitch, 14, .75f}};
    int steps = std::max(1, (int)std::ceil(dt / .006f)); float h = dt / steps; settling_ = false;
    for (int i = 0; i < SPRINGS; i++) {
        float target = pose_.*fs[i].f; Spring& q = spring_[i]; if (!sprung_) q = {target, 0};
        for (int k = 0; k < steps; k++) { q.v += (fs[i].w * fs[i].w * (target - q.x) - 2 * fs[i].z * fs[i].w * q.v) * h; q.x += q.v * h; }
        // Breathing moves `squash` all the time, so it doesn't count as still settling.
        if (fs[i].f != &Pose::squash && (std::fabs(q.v) > .03f || std::fabs(target - q.x) > .004f)) settling_ = true;
        pose_.*fs[i].f = q.x;
    }
    sprung_ = true;
}

bool Character::supports(Act a, const Species& sp) {
    if (!sp.sprite) return true;
    switch (a) { case Act::Stand: case Act::Move: case Act::Brake: case Act::Sit: case Act::Lie: case Act::Sleep: case Act::Wake: case Act::SwatL: case Act::SwatR: case Act::Pounce: return true; default: return false; }
}
// Frames are held, as in drawn animation, rather than blended into each other: blending two drawings
// of a leg shows two legs. Only a change of action cross-fades.
SpriteView Character::spriteRaw() const {
    SpriteView v; v.face = face_; v.lift = pose_.lift;
    switch (act_) {
        case Act::Move: v.clip = ClipWalk; v.frame = std::floor(phase_ * spriteFrames(ClipWalk)); break;
        case Act::Sit: case Act::Lick: case Act::FaceWash: case Act::Yawn: case Act::Scratch: case Act::LookAround: {
            v.clip = ClipSit; float k = std::fmod(std::max(0.f, t_ - 2.5f), 5.f);      // every few seconds the last second replays: a blink, a tail flick
            v.frame = t_ < 2.5f ? std::min(15.f, t_ * 13) : k < .9f ? 8 + k * 8 : 15; break; }
        case Act::Lie: case Act::RollOver: v.clip = ClipSleep; v.frame = std::min(9.f, lieFrom_ + t_ * 8); break;
        case Act::Sleep: v.clip = ClipSleep; v.frame = std::min(15.f, lieFrom_ + t_ * 8); break;
        case Act::Wake: v.clip = ClipSleep; v.frame = std::max(0.f, 15 - t_ / duration(Act::Wake) * 15); break;
        // Drawing 6 of the swat has a smeared tail, so both orders skip it.
        case Act::SwatL: case Act::SwatR: { static const int order[] = {3, 4, 5, 7, 8, 9}; v.clip = ClipSwat; v.frame = (float)order[std::min(5, (int)(t_ / duration(act_) * 6))]; break; }
        case Act::Pounce: { static const int order[] = {1, 2, 3, 4, 5, 7, 8, 9, 10, 11}; v.clip = ClipSwat; v.frame = (float)order[std::min(9, (int)(t_ / duration(act_) * 10))]; break; }
        default: break;      // standing: the first walk frame
    }
    return v;
}
SpriteView Character::sprite() const {
    SpriteView v = spriteRaw(); if (fade_ >= 1) return v;
    if (prev_.clip == v.clip && std::floor(prev_.frame) == std::floor(v.frame)) return v;
    SpriteView o = prev_; o.clipB = v.clip; o.frameB = v.frame; o.mix = smooth(fade_); o.face = v.face; o.lift = v.lift; return o;
}
int Character::suggestedFps(int maxFps) const {
    if (allSpecies()[species_].sprite) {      // drawings change about 12 times a second; only travel and turning need more
        if (act_ == Act::Move || act_ == Act::Drag || act_ == Act::Hold || act_ == Act::Hop || fade_ < 1 || face_ != faceTo_ || still_ < .3f) return maxFps;
        if (act_ == Act::Sleep && t_ > 2) return std::min(maxFps, 4);
        return std::min(maxFps, 16);
    }
    // Full rate whenever something visibly moves; a slow tick when only breathing is left.
    if (act_ == Act::Move || act_ == Act::Drag || act_ == Act::Hold || blendT_ < 1) return maxFps;
    if (duration(act_) < 1e8f || settling_ || blink_ < 1 || ear_ < 1 || still_ < .6f) return std::min(maxFps, 60);
    if (act_ == Act::Sleep) return std::min(maxFps, 12);
    if (bout_ > .01f) return std::min(maxFps, 60);
    return std::min(maxFps, 20);
}
void Character::bounds(float s, int& l, int& t, int& w, int& h) { l = -(int)std::ceil(102 * s) - 6; w = -2 * l; t = -(int)std::ceil(108 * s) - 6; h = (int)std::ceil(146 * s) + 12; }
void Character::drawAt(plutovg_canvas_t* c, V2 g, float s, const DrawStyle& st) const {
    const Species& sp = allSpecies()[species_];
    if (sp.sprite) { SpriteView v = sprite(); drawCharacter(c, sp, pose_, heading_, g, s, st, &v); return; }
    drawCharacter(c, sp, pose_, heading_, g, s, st);
}
void Character::draw(plutovg_canvas_t* c, V2 o, float dpi, const DrawStyle& st) const { drawAt(c, pos_ - o, scale_ * dpi, st); }
}  // namespace ace
