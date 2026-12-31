#include "rig.h"
#include <cstring>
namespace ace {
static float lum(Color c) { return .3f * c.r + .59f * c.g + .11f * c.b; }
Pose blend(const Pose& a, const Pose& b, float t) {
    Pose r; const float* x = (const float*)&a; const float* y = (const float*)&b; float* o = (float*)&r;
    for (int i = 0; i < POSE_FLOATS; i++) o[i] = x[i] + (y[i] - x[i]) * t;
    return r;
}
namespace {
struct M3 { V3 f, s, u; V3 operator()(float a, float b, float c) const { return f * a + s * b + u * c; } };
M3 mul(const M3& a, float yaw, float pitch, float roll) {
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
    V3 f = a(cy * cp, sy * cp, sp), s = a(-sy, cy, 0), u = a(-cy * sp, -sy * sp, cp);
    return {f, s * cr + u * sr, u * cr - s * sr};
}
constexpr V3 VIEW{0, CAM_COS, CAM_SIN};
struct Ball { V3 p; float r; };
struct SBall { V2 p; float r; };

struct Artist {
    plutovg_canvas_t* cv; V2 o; float k;
    plutovg_path_t* path = plutovg_path_create();
    ~Artist() { plutovg_path_destroy(path); }
    V2 scr(V3 p) const { return {o.x + p.x * k, o.y + (p.y * CAM_SIN - p.z * CAM_COS) * k}; }
    static float depth(V3 p) { return dot(p, VIEW); }

    // Convex hull of two circles, wound consistently so unions fill cleanly.
    void hull(SBall a, SBall b) {
        V2 d = b.p - a.p; float L = len(d);
        if (L <= std::fabs(a.r - b.r) + 1e-3f) {
            SBall& m = a.r > b.r ? a : b; ring(m, 0, 2 * PI, true); plutovg_path_close(path); return;
        }
        float base = atan2f(d.y, d.x), off = acosf(clampf((a.r - b.r) / L, -1, 1));
        ring(a, base + off, base + 2 * PI - off, true);
        ring(b, base - off, base + off, false);
        plutovg_path_close(path);
    }
    void ring(SBall c, float a0, float a1, bool move) {
        int n = std::max(3, (int)(std::fabs(a1 - a0) * std::sqrt(std::max(c.r, 1.f)) * .95f));
        for (int i = 0; i <= n; i++) {
            float a = lerp(a0, a1, (float)i / n); V2 q{c.p.x + cosf(a) * c.r, c.p.y + sinf(a) * c.r};
            if (i == 0 && move) plutovg_path_move_to(path, q.x, q.y); else plutovg_path_line_to(path, q.x, q.y);
        }
    }
    void sweep(const Ball* b, int n, float grow = 0) {
        plutovg_path_reset(path);
        addSweep(b, n, grow);
    }
    void addSweep(const Ball* b, int n, float grow = 0) {
        if (n == 1) { hull({scr(b[0].p), b[0].r * k + grow}, {scr(b[0].p), b[0].r * k + grow}); return; }
        // Skip balls that add nothing visible: every extra hull is edges the rasteriser has to walk.
        SBall last{scr(b[0].p), b[0].r * k + grow}; 
        for (int i = 1; i < n; i++) {
            SBall q{scr(b[i].p), b[i].r * k + grow}; 
            if (i + 1 < n && len(q.p - last.p) < last.r * .55f && std::fabs(q.r - last.r) < last.r * .12f) continue;
            hull(last, q); last = q;
        }
    }
    void fill(Color c) { setColor(cv, c); plutovg_canvas_fill_path(cv, path); }
    void poly(const V2* p, int n, float round, Color c) {  // closed smooth-cornered polygon
        plutovg_path_reset(path);
        plutovg_path_move_to(path, p[0].x, p[0].y);
        for (int i = 1; i < n; i++) plutovg_path_line_to(path, p[i].x, p[i].y);
        plutovg_path_close(path); setColor(cv, c); plutovg_canvas_fill_path(cv, path);
        if (round > 0) { plutovg_canvas_set_line_width(cv, round); plutovg_canvas_set_line_join(cv, PLUTOVG_LINE_JOIN_ROUND); plutovg_canvas_stroke_path(cv, path); }
    }
    void line(const V2* p, int n, float w, Color c) {
        if (n < 2) return;
        plutovg_path_reset(path); plutovg_path_move_to(path, p[0].x, p[0].y);
        if (n == 3) plutovg_path_quad_to(path, p[1].x * 2 - (p[0].x + p[2].x) / 2, p[1].y * 2 - (p[0].y + p[2].y) / 2, p[2].x, p[2].y);
        else for (int i = 1; i < n; i++) plutovg_path_line_to(path, p[i].x, p[i].y);
        plutovg_canvas_set_line_cap(cv, PLUTOVG_LINE_CAP_ROUND); plutovg_canvas_set_line_join(cv, PLUTOVG_LINE_JOIN_ROUND);
        plutovg_canvas_set_line_width(cv, w * k); setColor(cv, c); plutovg_canvas_stroke_path(cv, path);
    }
};

// A flat shape painted on the surface of a sphere; foreshortens and hides as it turns away.
struct Decal {
    bool visible = false; float facing = 0; V2 c, ex, ey;
    V2 at(float x, float y) const { return c + ex * x + ey * y; }
};
Decal decal(const Artist& a, V3 center, float r, const M3& m, float az, float el, float rx, float ry, float rot = 0) {
    V3 n = m(cosf(az) * cosf(el), sinf(az) * cosf(el), sinf(el));
    V3 t = m(-sinf(az), cosf(az), 0), b = cross(n, t);
    if (dot(b, m.u) < 0) b = b * -1;
    V3 t2 = t * cosf(rot) + b * sinf(rot), b2 = b * cosf(rot) - t * sinf(rot);
    Decal d; d.facing = dot(n, VIEW); d.visible = d.facing > 0.02f;
    V2 z = a.scr({0, 0, 0});
    d.c = a.scr(center + n * r); d.ex = (a.scr(t2 * rx) - z); d.ey = (a.scr(b2 * ry) - z);
    return d;
}
void blob(Artist& a, const Decal& d, Color c, float power = 2) {
    if (!d.visible) return;
    plutovg_path_reset(a.path);
    for (int i = 0; i < 26; i++) {
        float t = i * 2 * PI / 26, x = cosf(t), y = sinf(t);
        if (power != 2) { x = copysignf(powf(std::fabs(x), 2 / power), x); y = copysignf(powf(std::fabs(y), 2 / power), y); }
        V2 p = d.at(x, y);
        if (i) plutovg_path_line_to(a.path, p.x, p.y); else plutovg_path_move_to(a.path, p.x, p.y);
    }
    plutovg_path_close(a.path); a.fill(c);
}
}  // namespace

// Two-bone leg solver. Returns the middle joint; `bend` is the side it pokes out on.
// A leg may stretch a little (cartoon reach) before the paw is pulled off its target.
static V3 solveLeg(V3 a, V3& c, float l1, float l2, V3 bend) {
    V3 d = c - a; float L = len(d), reach = l1 + l2;
    if (L > reach * .985f) { float k = std::min(1.22f, L / (reach * .985f)); l1 *= k; l2 *= k; reach *= k; }
    if (L > reach * .985f) { c = a + d * (reach * .985f / L); d = c - a; L = reach * .985f; }
    V3 n = d * (1 / std::max(L, 1e-3f));
    float x = clampf((l1 * l1 - l2 * l2 + L * L) / (2 * std::max(L, 1e-3f)), -l1, l1), h = std::sqrt(std::max(0.f, l1 * l1 - x * x));
    V3 b = bend - n * dot(bend, n); float bl = len(b); b = bl > 1e-3f ? b * (1 / bl) : V3{0, 0, 1};
    return a + n * x + b * h;
}
constexpr float HEAD_SCALE = .80f;   // the head is modelled at one size and drawn a little smaller
constexpr float BODY_PIVOT = 8;     // height of the body's own axis when it rolls over

struct Skeleton {
    const Species& sp; const Pose& p; float heading;
    M3 hipM, chestM, headM; V3 hip, chest, head, origin;
    float R;
    Skeleton(const Species& sp, const Pose& p, float heading) : sp(sp), p(p), heading(heading) {
        M3 g{{cosf(heading), sinf(heading), 0}, {-sinf(heading), cosf(heading), 0}, {0, 0, 1}};
        origin = {0, 0, p.lift};
        M3 b = mul(g, 0, 0, p.roll);
        base = b;
        float mid = (p.hipF + p.chestF) / 2 * sp.bodyLen, half = (p.chestF - p.hipF) / 2 * sp.bodyLen;
        float c = p.curl * .5f, k = std::fabs(c) > .01f ? sinf(c) / c : 1, q = std::fabs(c) > .01f ? (1 - cosf(c)) / c : 0;
        float leg = (sp.legLen - 1) * 17;   // standing height is mostly leg, so short-legged animals sit much lower
        float hz = p.hipZ + leg * clampf((p.hipZ - 9) / 17, 0, 1), cz = p.chestZ + leg * clampf((p.chestZ - 9) / 17, 0, 1);
        hip = place(mid - half * k, half * q, hz);
        chest = place(mid + half * k, half * q, cz);
        midPt = place(mid, 0, (hz + cz) / 2 + p.arch + .9f * clampf((hz - 10) / 12, 0, 1));
        hipM = mul(b, -c, 0, 0); chestM = mul(b, c, 0, 0);
        head = chest + chestM(p.headF * 1.15f, p.headS, p.headZ * .80f);
        // Illustrator's cheat: in profile the face opens a little toward the viewer.
        float away = wrapAngle(PI / 2 - (heading + c + p.headYaw));
        headM = mul(chestM, p.headYaw + .52f * sinf(away) * (1 - smooth(std::fabs(p.roll))), p.headPitch, p.headRoll);
        R = 15.2f * sp.headSize;
    }
    V3 place(float f, float s, float z) const {  // rotate about the body's own axis height when rolling
        float pivot = BODY_PIVOT; return origin + base(f, s, z - pivot) + V3{0, 0, pivot};
    }
    V3 spine(float t) const { float u = 1 - t; return hip * (u * u) + (midPt * 2 - (hip + chest) * .5f) * (2 * u * t) + chest * (t * t); }
    float radius(float t) const {
        float r = lerp(7.3f, 9.0f, t) - sinf(t * PI) * 1.25f;   // deep chest, tucked belly   // deep chest, tucked waist
        return (r + p.squash * 1.1f) * sp.bodyFat * lerp(1, .95f, clampf(-p.squash, 0, 1));
    }
    V3 pawPos(int i) const {
        bool front = i < 2; const float* q = p.paw[i];
        if (front) { V3 c = chest - base.u * 0; float df = q[0] - p.chestF; V3 o = groundOf(c); return o + chestM(df, q[1] * sp.bodyFat, 0) + base.u * q[2]; }
        V3 o = groundOf(hip); return o + hipM(q[0] - p.hipF, q[1] * sp.bodyFat, 0) + base.u * q[2];
    }
    V3 groundOf(V3 c) const {
        // Project down the body's up axis to its ground plane (which turns with roll).
        V3 pivot = origin + V3{0, 0, BODY_PIVOT}; float h = dot(c - pivot, base.u) + BODY_PIVOT; return c - base.u * h;
    }
    V3 shoulder(int i) const {
        float s = (i % 2 ? 1 : -1) * 4.0f * sp.bodyFat;
        return i < 2 ? chest + chestM(1.f, s, -3.f) : hip + hipM(-1.5f, s * 1.2f, -1.f);
    }
    M3 base; V3 midPt;
};
V2 pawPosition(const Species& sp, const Pose& p, float heading, int paw, float scale) {
    Skeleton s(sp, p, heading); V3 q = s.pawPos(paw);
    return {q.x * scale, (q.y * CAM_SIN - q.z * CAM_COS) * scale};
}

void drawCharacter(plutovg_canvas_t* cv, const Species& src, const Pose& p, float heading, V2 ground, float scale, const DrawStyle& st, const SpriteView* view) {
    if (src.sprite) { drawSprite(cv, src, view ? *view : spriteStill(p, heading), ground, scale, st); return; }
    Species sp = src;
    if (st.grade.brightness != 1 || st.grade.saturation != 1 || st.grade.contrast != 1 || st.grade.tint.a > 0)
        for (Color* c : {&sp.fur, &sp.belly, &sp.dark, &sp.stripe, &sp.patch, &sp.ear}) *c = apply(st.grade, *c);
    Skeleton sk(sp, p, heading);
    Artist a{cv, ground, scale};
    plutovg_canvas_save(cv);
    plutovg_canvas_set_opacity(cv, st.opacity);
    const bool neon = sp.pattern == Pattern::Neon;
    Color line = st.outlineColor.a > 0 ? st.outlineColor : sp.outline;
    float ow = 1.15f * st.outline * std::pow(scale, .8f);   // line art
    Color fur = sp.fur, lite = mix(fur, {1, 1, 1}, neon ? .10f : .22f), shade = mix(fur, sp.dark, .75f);
    const bool darkCoat = lum(sp.fur) < .26f;
    Color inner = darkCoat ? mix(sp.fur, {1, 1, 1}, .24f) : mix(line, shade, .30f);   // inner line art where one form overlaps another
    Color shadowC = darkCoat ? Color{0, 0, 0, .36f} : Color{.22f, .10f, .32f, neon ? .28f : .19f};   // one hard-edged shadow tone, as in cel animation
    auto celLinear = [&](V2 c, V2 n, float r, float cut) { plutovg_gradient_stop_t gs[4] = {{0, pv(shadowC.alpha(0))}, {cut, pv(shadowC.alpha(0))}, {cut + .04f, pv(shadowC)}, {1, pv(shadowC)}}; plutovg_canvas_set_linear_gradient(cv, c.x - n.x * r, c.y - n.y * r, c.x + n.x * r, c.y + n.y * r, PLUTOVG_SPREAD_METHOD_PAD, gs, 4, nullptr); plutovg_canvas_paint(cv); };

    // ---- ground shadow ----
    if (st.shadow > 0) {
        V2 c = a.scr({(sk.hip.x + sk.chest.x) / 2, (sk.hip.y + sk.chest.y) / 2, 0});
        float k = 1 / (1 + p.lift * .03f), w = (17 + std::fabs(cosf(heading)) * 9) * scale * k, h = (9 + std::fabs(sinf(heading)) * 5) * scale * k;
        plutovg_canvas_save(cv); plutovg_canvas_translate(cv, c.x, c.y); plutovg_canvas_scale(cv, w, h);
        Color s0{0.05f, 0.04f, 0.1f, .30f * st.shadow * k};
        plutovg_gradient_stop_t gs[3] = {{0, pv(s0)}, {.6f, pv(s0.alpha(.6f))}, {1, pv(s0.alpha(0))}};
        plutovg_canvas_set_radial_gradient(cv, 0, 0, 1, 0, 0, 0, PLUTOVG_SPREAD_METHOD_PAD, gs, 3, nullptr);
        plutovg_canvas_circle(cv, 0, 0, 1); plutovg_canvas_fill(cv); plutovg_canvas_restore(cv);
    }

    // ---- build parts ----
    // The head is built in its own, slightly smaller space around its centre.
    const V2 bodyO = a.o; const float bodyK = a.k; V2 hc0 = a.scr(sk.head);
    const V2 headO = hc0 - (hc0 - bodyO) * HEAD_SCALE; const float headK = bodyK * HEAD_SCALE;
    auto headSpace = [&](bool on) { a.o = on ? headO : bodyO; a.k = on ? headK : bodyK; };
    Ball body[9]; for (int i = 0; i < 9; i++) { float t = i / 8.f; body[i] = {sk.spine(t), sk.radius(t)}; }
    Ball neck[2] = {{sk.chest + sk.chestM(2, 0, 1.5f), 6.7f * sp.bodyFat}, {sk.chest + (sk.head - sk.chest) * .8f, 5.5f}};
    float R = sk.R, ck = sp.cheeks;
    auto hp = [&](float f, float s, float u) { return sk.head + sk.headM(f, s, u); };
    Ball skull[3] = {{hp(0, -3.3f, 1), R * .90f}, {hp(0, 0, 1.0f), R * .93f}, {hp(0, 3.3f, 1), R * .90f}};
    Ball cheekL[2] = {{hp(2.5f, 0, -3.5f), R * .78f}, {hp(2.4f, -6.0f * ck, -4.8f), R * .58f * (.75f + .25f * ck)}};
    Ball cheekR[2] = {cheekL[0], {hp(2.4f, 6.0f * ck, -4.8f), cheekL[1].r}};
    float sn = sp.snout;
    Ball muzzle[2] = {{hp(R * .63f, 0, -6.2f), 5.4f + sn}, {hp(R * .85f + sn * 7.5f, 0, -6.0f - sn * .6f), 4.2f - sn * .2f}};

    // Legs: shoulder or hip, a bending joint, then wrist or hock, then the paw.
    struct Leg { Ball b[4]; int n; Ball paw[2]; float d; int i; } legs[4];
    for (int i = 0; i < 4; i++) {
        bool front = i < 2; Leg& L = legs[i]; L.i = i; float side = i % 2 ? 1.f : -1.f, fat = std::sqrt(sp.bodyFat), ll = lerp(1, sp.legLen, .92f);
        const M3& m = front ? sk.chestM : sk.hipM;
        V3 root = sk.shoulder(i), paw = sk.pawPos(i) + sk.base.u * 2.2f, joint, end;
        float up = clampf(sk.p.paw[i][2] / 8, 0, 1);            // a lifted paw droops at the wrist
        if (front) {
            end = paw + m(-.9f - up * 1.2f, 0, 2.7f);
            joint = solveLeg(root, end, 9.9f * ll, 10.9f * ll, m(-1, side * .12f, .15f));
            L.b[0] = {root, 4.4f * fat}; L.b[1] = {joint, 2.55f * fat}; L.b[2] = {end, 1.95f * fat}; L.n = 3;
            paw = end + m(.9f + up * 1.2f, 0, -2.7f);
        } else {
            end = paw + m(-3.2f, 0, 6.8f - up * 1.6f);          // the hock
            joint = solveLeg(root, end, 11.2f * ll, 10.6f * ll, m(1, side * .18f, .45f));
            L.b[0] = {root, 6.6f * fat}; L.b[1] = {joint, 3.2f * fat}; L.b[2] = {end, 1.9f * fat}; L.b[3] = {end + (paw - end) * .8f, 1.9f * fat}; L.n = 4;
            paw = end + m(3.2f, 0, -6.8f + up * 1.6f);
        }
        L.paw[0] = {paw + m(-.3f, 0, 0), 2.6f * fat}; L.paw[1] = {paw + m(2.5f, 0, -.3f), 2.5f * fat};
        L.d = Artist::depth({root.x, root.y, 0}) + (i % 2 ? .01f : 0) + (front ? 1.f : 0);
        if (paw.z > 12) L.d += (paw.y - sk.chest.y) * 1.2f + (dot(m.s, VIEW) * side > .1f ? 9 : -4);
    }
    Ball tail[10]; int tn = 10; float tr = 2.6f, tl = 5.7f; bool taper = true;
    switch (sp.tail) {
        case Tail::Plush: tr = 5.2f; tl = 4.9f; break; case Tail::Bushy: tr = 6.2f; tl = 5.0f; break;
        case Tail::Curled: tr = 4.2f; tl = 3.0f; break; case Tail::Stub: tr = 4.4f; tl = 1.5f; tn = 3; taper = false; break; default: break;
    }
    {
        V3 q = sk.hip + sk.hipM(-6.4f * sp.bodyFat, 0, 2.2f);
        if (sp.tail == Tail::Stub) q = sk.hip + sk.hipM(-8.4f * sp.bodyFat, 0, 2.5f);
        float pitch = p.tailPitch, yaw = p.tailYaw + PI, curl = p.tailCurl;
        if (sp.tail == Tail::Curled) { pitch = std::max(pitch, 1.25f); curl = .42f; }
        for (int i = 0; i < tn; i++) {
            float t = (float)i / (tn - 1), r = tr;
            if (sp.tail == Tail::Slim) r = lerp(2.7f, 1.6f, t);
            else if (taper) r = tr * (.52f + .62f * sinf(clampf(t * 1.12f, 0, 1) * PI * .78f + .15f)) * (t > .9f ? .72f : 1);
            tail[i] = {q, r};
            float sway = p.tailWave * sinf(p.tailPhase - t * 2.6f) * (.3f + t);
            V3 d = sk.hipM(cosf(yaw + sway) * cosf(pitch), sinf(yaw + sway) * cosf(pitch), sinf(pitch));
            q = q + d * tl; if (q.z < r * .9f && p.roll == 0) q.z = r * .9f;
            pitch += curl * (i < 3 ? .35f : 1); yaw += p.tailBend;
        }
    }
    float tailD = Artist::depth({tail[tn / 2].p.x, tail[tn / 2].p.y, 0});
    float bodyD = Artist::depth({(sk.hip.x + sk.chest.x) / 2, (sk.hip.y + sk.chest.y) / 2, 0});
    float headD = Artist::depth({sk.head.x, sk.head.y, 0}) + (sk.head.z - 28) * .1f;

    // ---- ears ----
    headSpace(true);
    struct EarShape { V2 pt[9]; V2 in[7]; int n = 0, m = 0; bool front = false; float d = 0; Ball cone[2]; } ears[2];
    for (int e = 0; e < 2; e++) {
        float sd = e ? 1 : -1, back = e ? p.earR : p.earL; EarShape& E = ears[e];
        float h = 16.5f, w = 7.6f, az = .64f; float lean = .32f;
        switch (sp.ears) {
            case Ear::Large: h = 15.5f; w = 7.3f; az = .66f; break; case Ear::Round: h = 7.2f; w = 6.2f; az = .78f; break;
            case Ear::Folded: h = 5.2f; w = 6.4f; az = .62f; break; case Ear::Long: h = 27; w = 5; az = .34f; lean = .14f; break;
            case Ear::Floppy: h = 15; w = 6; az = .95f; break; default: break;
        }
        // Ear base on the skull, a frame pointing outward from it.
        V3 bc = hp(-1.5f, sinf(az) * R * .80f * sd, cosf(az) * R * .82f + 1);
        V3 up = norm(sk.headM(-.10f - back * .75f, sd * (lean + back * .55f), 1 - back * .45f));
        V3 wd = norm(sk.headM(-.42f, sd * .82f, -.50f)); wd = norm(wd - up * dot(wd, up));
        if (sp.ears == Ear::Floppy) { up = norm(sk.headM(.12f, sd * .62f, -.78f + back * -.3f)); wd = norm(sk.headM(.95f, sd * .1f, .15f)); wd = norm(wd - up * dot(wd, up)); bc = hp(0, sinf(az) * R * .82f * sd, cosf(az) * R * .8f + 2.5f); }
        if (sp.ears == Ear::Folded) { up = norm(sk.headM(.62f, sd * .42f, .30f)); wd = norm(sk.headM(-.1f, sd * .8f, -.5f)); wd = norm(wd - up * dot(wd, up)); }
        if (sp.ears == Ear::Long) { up = norm(sk.headM(-.18f - back, sd * (.16f + back * .3f), 1 - back * .6f)); }
        V3 nrm = norm(cross(wd, up)); if (dot(nrm, sk.headM.f) < 0 && sp.ears != Ear::Floppy) nrm = nrm * -1;
        E.front = dot(nrm, VIEW) > -.05f; E.d = Artist::depth(bc);
        bool rounded = sp.ears == Ear::Round || sp.ears == Ear::Long || sp.ears == Ear::Floppy;
        { float tipR = rounded ? w * .62f : .9f; E.cone[0] = {bc + up * (h * .16f), w * (sp.ears == Ear::Long ? .8f : .92f)}; E.cone[1] = {bc + up * (h * .97f - tipR) + wd * (rounded ? 0 : w * .02f), tipR}; if (sp.ears == Ear::Folded) E.cone[1] = {bc + up * (h * .8f), w * .5f}; }
        V3 sink = up * -3.5f;
        auto P = [&](float x, float y) { return a.scr(bc + wd * (x * w) + up * (y * h) + nrm * (.12f * h * (1 - y) * (1 - x * x) * -.5f)); };
        auto put = [&](V2* o, int& n, float x, float y) { o[n++] = P(x, y); };
        if (rounded) {
            V2* o = E.pt; E.n = 0; o[E.n++] = a.scr(bc - wd * (w * .75f) + sink);
            float wide = sp.ears == Ear::Round ? 1.08f : 1.f;
            put(o, E.n, -wide, .30f); put(o, E.n, -wide * .92f, .72f); put(o, E.n, -.45f, .97f); put(o, E.n, .45f, .97f); put(o, E.n, wide * .92f, .72f); put(o, E.n, wide, .30f);
            o[E.n++] = a.scr(bc + wd * (w * .75f) + sink);
            E.m = 0; for (float x : {-.55f, -.5f, 0.f, .5f, .55f}) put(E.in, E.m, x, x == 0 ? .86f : std::fabs(x) < .52f ? .68f : .12f);
        } else {
            V2* o = E.pt; E.n = 0; o[E.n++] = a.scr(bc - wd * w + sink);
            put(o, E.n, -.98f, .14f); put(o, E.n, -.62f, .60f); put(o, E.n, -.08f, 1.f); put(o, E.n, .10f, 1.f); put(o, E.n, .74f, .56f); put(o, E.n, 1.05f, .06f);
            o[E.n++] = a.scr(bc + wd * w + sink);
            E.m = 0; put(E.in, E.m, -.66f, .10f); put(E.in, E.m, -.40f, .52f); put(E.in, E.m, 0, .84f); put(E.in, E.m, .48f, .48f); put(E.in, E.m, .72f, .06f);
        }
    }

    headSpace(false);

    // ---- silhouette pass: one clean outline around the whole animal ----
    auto silhouette = [&](float g, Color c) {
        setColor(cv, c);
        plutovg_path_reset(a.path);
        a.addSweep(tail, tn, g); a.addSweep(body, 9, g); a.addSweep(neck, 2, g);
        for (auto& L : legs) { a.addSweep(L.b, L.n, g); a.addSweep(L.paw, 2, g); }
        headSpace(true); a.addSweep(skull, 3, g); a.addSweep(cheekL, 2, g); a.addSweep(cheekR, 2, g); a.addSweep(muzzle, 2, g); headSpace(false);
        headSpace(true); for (auto& E : ears) a.addSweep(E.cone, 2, g); headSpace(false);
        plutovg_canvas_fill_path(cv, a.path);
    };
    float glow = std::max(st.glow, neon ? .55f : 0.f);
    if (glow > 0) { Color g = st.glow > 0 ? st.glowColor : line; for (int i = 4; i >= 1; i--) silhouette(ow + i * 1.6f * scale * (.6f + glow), g.alpha(.085f * glow * (5 - i) * .8f)); }
    if (ow > .05f) { if (glow <= 0) silhouette(ow + 1.0f * std::pow(scale, .6f), Color{1, 1, 1, darkCoat ? .62f : .34f}); silhouette(ow, line); }   // a pale halo keeps dark coats readable on dark desktops

    // ---- colour helpers ----
    bool points = sp.pattern == Pattern::Pointed, panda = sp.pattern == Pattern::RedPanda, tux = sp.pattern == Pattern::Tuxedo;
    auto shadeSweep = [&](const Ball*, int, Color c, float dim) {   // flat colour; parts on the far side take one darker step
        setColor(cv, mix(c, darkCoat ? Color{1, 1, 1} : mix(c, line, .6f), dim * (darkCoat ? .16f : .34f)));
    };
    auto contour = [&](const Ball* b, int n) { a.sweep(b, n, .7f * std::pow(scale, .7f)); a.fill(inner); };

    auto drawTail = [&] {
        contour(tail, tn); a.sweep(tail, tn); shadeSweep(tail, tn, points ? sp.dark : fur, 0); plutovg_canvas_fill_path(cv, a.path);
        auto seg = [&](int i, int n, Color c) { a.sweep(tail + i, n); a.fill(c); };
        if (points) for (int i = 1; i < tn - 1; i++) seg(i, 2, mix(sp.fur, sp.stripe, clampf(i * .22f + .3f, 0, 1)));
        if (sp.pattern == Pattern::Tabby || panda) for (int i = 2; i < tn - 2; i += 2) seg(i, 2, panda ? mix(fur, sp.patch, .55f) : sp.stripe);
        if (sp.pattern == Pattern::Tabby && tn > 3) seg(tn - 2, 2, sp.stripe);
        if (sp.pattern == Pattern::Calico) { seg(1, 3, sp.patch); seg(6, 4, sp.stripe); }
        if (tux) seg(tn - 2, 2, sp.belly);
        if (sp.pattern == Pattern::Mask && tn > 3) seg(tn - 3, 3, sp.belly);
        if (neon) for (int i = 2; i < tn - 1; i += 2) seg(i, 1, (i % 4 ? sp.patch : sp.stripe));
        if (sp.tail == Tail::Stub && !sp.isCat) { a.sweep(tail + 1, 2); a.fill(sp.belly); }
    };
    // Cel shadow that follows the form: whatever a limb does not cover once it is slid toward the light.
    // The caller clips to the limb first. Each piece is convex, so "outside it" is one even-odd clip.
    auto celForm = [&](const Ball* b, int n, float amount) {
        const V2 light{-.55f, -.83f};
        plutovg_canvas_set_fill_rule(cv, PLUTOVG_FILL_RULE_EVEN_ODD);
        for (int i = 0; i + 1 < n; i++) {
            SBall p{a.scr(b[i].p), b[i].r * a.k}, q{a.scr(b[i + 1].p), b[i + 1].r * a.k};
            p.p = p.p + light * (p.r * amount + .35f * a.k); q.p = q.p + light * (q.r * amount + .35f * a.k);
            plutovg_path_reset(a.path); plutovg_path_add_rect(a.path, a.o.x - 400 * a.k, a.o.y - 400 * a.k, 800 * a.k, 800 * a.k); a.hull(p, q);
            plutovg_canvas_clip_path(cv, a.path);
        }
        plutovg_canvas_set_fill_rule(cv, PLUTOVG_FILL_RULE_NON_ZERO);
        setColor(cv, shadowC); plutovg_canvas_paint(cv);
    };
    auto drawLeg = [&](Leg& L) {
        bool front = L.i < 2; V3 out = (front ? sk.chestM.s : sk.hipM.s) * (L.i % 2 ? 1.f : -1.f);
        float dim = clampf(.42f - dot(out, VIEW) * .8f, 0, .62f);
        Color c = panda ? sp.belly : fur;
        if (points) c = mix(sp.fur, sp.stripe, .35f);
        if (sp.pattern == Pattern::Mask && !strcmp(sp.id, "fox")) c = mix(fur, sp.stripe, .1f);
        auto between = [&](int k, float t) { return Ball{L.b[k].p + (L.b[k + 1].p - L.b[k].p) * t, lerp(L.b[k].r, L.b[k + 1].r, t)}; };
        // Only the lower leg gets a contour: the shoulder and thigh melt into the body.
        Ball low[4]; int ln = 0; low[ln++] = between(0, .55f); for (int k = 1; k < L.n; k++) low[ln++] = L.b[k];
        contour(low, ln); contour(L.paw, 2);
        if (!front && dot(out, VIEW) > .1f) { a.sweep(L.b, 2, .7f * std::pow(scale, .7f)); a.fill(inner.alpha(.8f)); }   // haunch line
        a.sweep(L.b, L.n); shadeSweep(L.b, L.n, c, dim); plutovg_canvas_fill_path(cv, a.path);
        bool white = sp.pattern == Pattern::Tuxedo || sp.pattern == Pattern::Bicolor || (sp.pattern == Pattern::Calico);
        Color pc = points ? sp.stripe : white ? sp.belly : sp.pattern == Pattern::Tabby ? mix(fur, sp.belly, .75f) : sp.pattern == Pattern::Mask ? (!strcmp(sp.id, "fox") ? sp.stripe : sp.belly) : panda ? sp.belly : mix(c, lite, .5f);
        if (points || white || sp.pattern == Pattern::Mask) { Ball sock[3]; int k = front ? 1 : 2; sock[0] = between(k, front ? .45f : .1f); sock[1] = L.b[k + 1]; sock[2] = L.b[L.n - 1]; a.sweep(sock, 3); a.fill(mix(pc, mix(pc, line, .35f), dim)); }
        if (sp.pattern == Pattern::Tabby || neon) for (int k = 0; k < (front ? 2 : 2); k++) for (float t : {.42f, .78f}) {
            if (k == 0 || t > .5f) continue; Ball b = between(k, t); V3 ax = norm(L.b[k + 1].p - L.b[k].p), sd = norm(cross(ax, VIEW));
            V2 q[3] = {a.scr(b.p + sd * (b.r * .95f)), a.scr(b.p + sd * (b.r * .3f) + ax * .7f), a.scr(b.p - sd * (b.r * .3f))};
            a.line(q, 3, 1.35f, (neon && k ? sp.patch : sp.stripe).alpha(neon ? 1 : .75f * (1 - dim))); }
        a.sweep(L.paw, 2); Color pd = mix(pc, mix(pc, line, .45f), dim);
        setColor(cv, pd); plutovg_canvas_fill_path(cv, a.path);
        plutovg_canvas_save(cv); plutovg_path_reset(a.path); a.addSweep(L.b, L.n); a.addSweep(L.paw, 2); plutovg_canvas_clip_path(cv, a.path);
        celForm(L.b, L.n, .40f); plutovg_canvas_restore(cv);
    };
    auto drawBody = [&] {
        contour(body, 9); plutovg_canvas_save(cv);
        plutovg_path_reset(a.path); a.addSweep(body, 9); a.addSweep(neck, 2);
        shadeSweep(body, 9, fur, 0); plutovg_canvas_fill_path(cv, a.path);
        plutovg_canvas_clip_path(cv, a.path);
        auto spineM = [&](float t) { V3 f = norm(sk.spine(std::min(1.f, t + .05f)) - sk.spine(std::max(0.f, t - .05f))); V3 s = sk.base.s; s = norm(s - f * dot(s, f)); V3 u = cross(f, s); if (dot(u, sk.base.u) < 0) u = u * -1; return M3{f, s, u}; };
        // belly
        for (int i = 0; i < 7; i++) { float t = .12f + i * .13f; M3 m = spineM(t); Decal d = decal(a, sk.spine(t), sk.radius(t) * .96f, M3{m.f, m.s, m.u}, PI / 2, -1.35f, 7, 7.5f); blob(a, d, sp.belly.alpha(neon ? .5f : .9f)); }
        // chest bib
        { Decal d = decal(a, sk.chest, sk.radius(1) * .98f, sk.chestM, 0, -.12f, 6.6f, 9.5f);
          bool bib = tux || sp.pattern == Pattern::Bicolor || sp.pattern == Pattern::Mask || sp.pattern == Pattern::Tabby || sp.pattern == Pattern::Calico || sp.fluff > .5f;
          if (bib) blob(a, d, sp.belly.alpha(sp.pattern == Pattern::Tabby ? .8f : 1)); }
        auto patch = [&](float t, float az, float el, float rx, float ry, Color c, float rot) { M3 m = spineM(t); M3 q{m.f, m.s, m.u}; blob(a, decal(a, sk.spine(t), sk.radius(t), q, az, el, rx, ry, rot), c, 2.5f); };
        if (sp.pattern == Pattern::Calico) {
            patch(.22f, PI / 2, .75f, 10, 8.5f, sp.patch, .3f); patch(.70f, PI / 2, .55f, 7.5f, 9, sp.stripe, -.2f); patch(.12f, -PI / 2, .5f, 9, 9, sp.stripe, .4f);
            patch(.62f, -PI / 2, .7f, 10, 8, sp.patch, -.3f); patch(.45f, PI / 2, 1.35f, 6, 5, sp.stripe, 0); patch(.0f, PI, .3f, 7, 7, sp.patch, 0); }
        if (sp.pattern == Pattern::Bicolor && sp.tail != Tail::Stub) patch(.35f, PI / 2, 1.2f, 11, 9, sp.stripe.alpha(.75f), 0);
        if (points) { patch(.0f, PI, .4f, 10, 9, mix(fur, sp.stripe, .35f).alpha(.7f), 0); patch(.4f, PI / 2, 1.5f, 13, 9, mix(fur, sp.dark, .5f).alpha(.6f), 0); }
        if (sp.pattern == Pattern::Tabby || neon) {
            for (int i = 0; i < 3; i++) for (int side = -1; side <= 1; side += 2) {   // three clean bars a side
                float t = .24f + i * .25f; M3 m = spineM(t); V2 q[5]; int n = 0; float reach = i == 1 ? 1.05f : .85f;
                for (int j = 0; j < 5; j++) { float ph = .22f + j * reach / 4; V3 nn = m.s * (sinf(ph) * side) + m.u * cosf(ph); if (dot(nn, VIEW) < -.12f) continue; q[n++] = a.scr(sk.spine(t) + nn * sk.radius(t) + m.f * (sinf(j * .8f) * -1.6f)); }
                for (int j = 0; j + 1 < n; j++) a.line(q + j, 2, (neon ? 1.6f : 2.7f) * (1 - j * .15f), neon && i % 2 ? sp.patch : sp.stripe); }
            V2 q[7]; int n = 0; for (int i = 0; i < 7; i++) { float t = i / 6.f; M3 m = spineM(t); if (dot(m.u, VIEW) > 0) q[n++] = a.scr(sk.spine(t) + m.u * sk.radius(t)); }
            if (neon) a.line(q, n, 1.6f, sp.stripe); }
        { V2 h = a.scr(sk.hip), c = a.scr(sk.chest), d = c - h; float L = len(d); V2 n = L > 6 * scale ? V2{-d.y / L, d.x / L} : V2{.35f, .94f}; if (n.y < 0) n = n * -1; celLinear((h + c) * .5f, n, sk.radius(.5f) * scale * 1.3f, .58f); }
        plutovg_canvas_restore(cv);
        // chest tuft
        if ((sp.isCat || sp.pattern == Pattern::Mask) && dot(sk.chestM.f, VIEW) > .1f) for (int i = (sp.fluff > .5f ? -2 : -1); i <= (sp.fluff > .5f ? 2 : 1); i++) { V3 b = sk.chest + sk.chestM(sk.radius(1) * .9f, i * 3.1f, -2 - (2 - std::abs(i)) * 1.8f); V2 q[3] = {a.scr(b + sk.chestM.s * -1.8f), a.scr(b + V3{0, 0, -4.5f}), a.scr(b + sk.chestM.s * 1.8f)}; a.poly(q, 3, .8f * scale, sp.belly); }
    };
    auto drawEar = [&](EarShape& E) {
        Color c = points || sp.ears == Ear::Floppy ? sp.stripe : panda ? sp.patch : sp.pattern == Pattern::Mask && !strcmp(sp.id, "fox") ? sp.stripe : fur;
        if (sp.pattern == Pattern::Calico) c = &E == &ears[0] ? sp.patch : sp.stripe;
        V2 hi = a.scr(E.cone[1].p), lo = a.scr(E.cone[0].p);
        a.sweep(E.cone, 2, .8f * std::pow(scale, .7f)); a.fill(inner);
        (void)hi; (void)lo; a.sweep(E.cone, 2); a.fill(c);
        if (E.front && sp.ears != Ear::Floppy && sp.ears != Ear::Folded) { a.poly(E.in, E.m, 1.1f * scale, sp.ear);
 }
    };
    auto drawHead = [&] {
        headSpace(true); struct Back { decltype(headSpace)& f; ~Back() { f(false); } } back{headSpace};
        for (auto& E : ears) if (!(sp.ears == Ear::Folded || sp.ears == Ear::Floppy)) drawEar(E);
        const M3& hm = sk.headM;
        // cheek tufts
        if (!neon) for (int s = -1; s <= 1; s += 2) { V3 c = (s < 0 ? cheekL : cheekR)[1].p; float r = cheekL[1].r; V3 side = hm.s * (float)s; if (std::fabs(side.x) < .35f) continue; for (int i = 0; i < 2; i++) { V3 b = c + side * (r * .72f) + hm.u * (1.0f - i * 3.6f); V2 q[3] = {a.scr(b + hm.u * 1.8f), a.scr(b + side * (4.0f + sp.fluff * 1.8f) - hm.u * 1.6f), a.scr(b - hm.u * 1.8f)}; Color c2 = points || tux || panda || sp.pattern == Pattern::Solid ? fur : mix(fur, sp.belly, sp.pattern == Pattern::Calico || sp.pattern == Pattern::Mask ? 1 : .0f); plutovg_path_reset(a.path); plutovg_path_move_to(a.path, q[0].x, q[0].y); plutovg_path_line_to(a.path, q[1].x, q[1].y); plutovg_path_line_to(a.path, q[2].x, q[2].y); plutovg_canvas_set_line_width(cv, ow * 1.2f); setColor(cv, line); plutovg_canvas_set_line_join(cv, PLUTOVG_LINE_JOIN_ROUND); plutovg_canvas_stroke_path(cv, a.path); a.poly(q, 3, 0, mix(c2, line, .10f)); V2 in[3] = {q[0], a.scr(b - side * 3.f), q[2]}; a.poly(in, 3, .8f * scale, mix(c2, line, .09f)); } }
        float gm = .85f * std::pow(scale, .7f);
        plutovg_path_reset(a.path); a.addSweep(skull, 3, gm); a.addSweep(cheekL, 2, gm); a.addSweep(cheekR, 2, gm); a.fill(inner);
        plutovg_canvas_save(cv);
        plutovg_path_reset(a.path); a.addSweep(skull, 3); a.addSweep(cheekL, 2); a.addSweep(cheekR, 2);
        V2 hc = a.scr(sk.head); float hr = R * a.k;
        (void)hc; (void)hr; setColor(cv, fur);
        plutovg_canvas_fill_path(cv, a.path); plutovg_canvas_clip_path(cv, a.path);
        V3 C = sk.head + hm(0, 0, 0); auto D = [&](float az, float el, float rx, float ry, float rot = 0) { return decal(a, C, R, hm, az, el, rx, ry, rot); };
        // markings
        switch (sp.pattern) {
            case Pattern::Tabby: case Pattern::Neon: {
                float aw = neon ? .75f : 1; Color s1 = sp.stripe.alpha(neon ? 1 : .88f), s2 = neon ? sp.patch : s1;
                blob(a, D(0, .98f, 1.35f * aw, 5.2f), s1); blob(a, D(-.30f, .92f, 1.25f * aw, 4.4f, .10f), s2); blob(a, D(.30f, .92f, 1.25f * aw, 4.4f, -.10f), s2);
                for (int s = -1; s <= 1; s += 2) { blob(a, D(s * 1.18f, .02f, 5, 1.15f * aw, s * .22f), s1); blob(a, D(s * 2.3f, .75f, 1.6f, 5, s * -.4f), s1); }
                blob(a, D(PI, 1.0f, 1.6f, 6), s1); break; }
            case Pattern::Calico: blob(a, D(-1.0f, .95f, 8, 7.5f, .2f), sp.patch, 2.5f); blob(a, D(1.1f, .95f, 7.5f, 8, -.2f), sp.stripe, 2.5f); blob(a, D(2.6f, .4f, 8, 8), sp.patch); break;
            case Pattern::Pointed: { int ragdoll = sp.fluff > .5f; blob(a, D(0, .0f, 13, 11.5f), mix(fur, sp.stripe, .42f)); blob(a, D(0, -.12f, 10, 9.6f), mix(fur, sp.stripe, ragdoll ? .6f : .78f)); if (ragdoll) { blob(a, D(0, .15f, 2.6f, 11), sp.belly); blob(a, D(0, -.55f, 8, 6), sp.belly); } break; }
            case Pattern::Tuxedo: blob(a, D(0, -.52f, 8.6f, 6.6f), sp.belly); blob(a, D(0, .05f, 2.0f, 8), sp.belly); break;
            case Pattern::Bicolor: blob(a, D(0, .25f, 3.4f, 15), sp.belly); blob(a, D(0, -.45f, 10, 7.5f), sp.belly); break;
            case Pattern::Mask: for (int s = -1; s <= 1; s += 2) { blob(a, D(s * .95f, -.38f, 7.5f, 6.8f, s * -.35f), sp.belly); if (strcmp(sp.id, "fox")) blob(a, D(s * .42f, .52f, 2.3f, 1.5f), sp.belly); } blob(a, D(0, -.62f, 8, 6), sp.belly); break;
            case Pattern::RedPanda: for (int s = -1; s <= 1; s += 2) { blob(a, D(s * .95f, -.18f, 5.6f, 5), sp.patch); blob(a, D(s * .55f, .55f, 3.2f, 1.9f), sp.patch); blob(a, D(s * .62f, -.35f, 1.7f, 6, s * .25f), sp.stripe); } blob(a, D(0, -.45f, 7, 5.5f), sp.patch); break;
            default: blob(a, D(0, -.5f, 7.6f, 5.8f), mix(fur, sp.belly, .8f)); break;
        }
        { float cx = hc.x - hr * .24f, cy = hc.y - hr * .34f, cr = hr * 1.5f; plutovg_gradient_stop_t gs[4] = {{0, pv(shadowC.alpha(0))}, {.80f, pv(shadowC.alpha(0))}, {.825f, pv(shadowC)}, {1, pv(shadowC)}}; plutovg_canvas_set_radial_gradient(cv, cx, cy, cr, cx, cy, 0, PLUTOVG_SPREAD_METHOD_PAD, gs, 4, nullptr); plutovg_canvas_paint(cv); }
        plutovg_canvas_restore(cv);
        if (sp.ears == Ear::Folded || sp.ears == Ear::Floppy) for (auto& E : ears) { plutovg_path_reset(a.path); V2* q = E.pt; plutovg_path_move_to(a.path, q[0].x, q[0].y); for (int i = 1; i < E.n; i++) plutovg_path_line_to(a.path, q[i].x, q[i].y); plutovg_path_close(a.path); setColor(cv, inner); plutovg_canvas_set_line_width(cv, 1.6f * scale + 2 * gm); plutovg_canvas_set_line_join(cv, PLUTOVG_LINE_JOIN_ROUND); plutovg_canvas_stroke_path(cv, a.path); drawEar(E); }

        // ---- face ----
        float faceV = dot(hm.f, VIEW);
        Color mc = points ? (sp.fluff > .5f ? sp.belly : mix(fur, sp.stripe, .7f)) : sp.pattern == Pattern::Neon ? mix(fur, sp.belly, .6f) : panda ? sp.patch : mix(fur, sp.belly, sp.pattern == Pattern::Solid ? .85f : sp.pattern == Pattern::Tabby ? .6f : 1);
        if (faceV > -.25f) {   // the muzzle is part of the head's surface: eyes and nose sit on top of it
            if (sn > .2f) { a.sweep(muzzle, 2, .6f * scale); a.fill(mix(mc, line, .30f).alpha(.55f)); }
            a.sweep(muzzle, 2); a.fill(mc);
        }
        for (int s = -1; s <= 1; s += 2) {
            float lid = clampf(s < 0 ? p.lidL : p.lidR, 0, 1), es = sp.eyeSize;
            float ew = 5.0f * es, eh = 5.9f * es; if (!sp.isCat) { ew *= .84f; eh *= .84f; }
            Decal d = D(s * .50f, .02f, ew, eh); if (d.facing < .10f) continue;
            // Flatten the vertical slightly less than true projection: eyes carry the expression.
            float fade = clampf((d.facing - .10f) * 6, 0, 1);
            Color lineC = mix(line, {0, 0, 0}, .25f); if (neon) lineC = Color::hex(0x0a0718);
            if (lid > .86f) { V2 q[3] = {d.at(-1.02f, .02f), d.at(0, -.48f), d.at(1.02f, .02f)}; a.line(q, 3, 1.45f, (neon ? sp.eye : lineC).alpha(fade)); continue; }
            plutovg_canvas_save(cv); plutovg_canvas_set_opacity(cv, st.opacity * fade);
            Decal rim = D(s * .50f, .02f, ew + .6f, eh + .6f); rim.c = rim.at(0, .09f);   // heavier on top, like a lash line
            auto lidPath = [&](const Decal& q) { plutovg_path_reset(a.path); for (int i = 0; i < 30; i++) { float t = i * 2 * PI / 30, x = cosf(t), y = sinf(t); float top = 1 - 1.75f * lid; if (y > 0) y = std::min(y, std::max(top, -.7f) + .12f * (1 - x * x)); V2 v = q.at(x, y); if (i) plutovg_path_line_to(a.path, v.x, v.y); else plutovg_path_move_to(a.path, v.x, v.y); } plutovg_path_close(a.path); };
            lidPath(rim); a.fill(lineC);
            lidPath(d); a.fill(sp.eye);
            plutovg_canvas_clip_path(cv, a.path);
            { Decal top = d; top.c = d.at(0, .62f); top.ex = d.ex * 1.2f; top.ey = d.ey * .78f; blob(a, top, mix(sp.eye, Color::hex(0x10142a), .34f)); Decal low = d; low.c = d.at(0, -.80f); low.ex = d.ex * .66f; low.ey = d.ey * .32f; blob(a, low, mix(sp.eye, {1, 1, 1}, .5f)); }   // deep above, bright below
            float lx = clampf(p.lookX, -1, 1) * .22f, ly = clampf(p.lookY, -1, 1) * .20f;
            float pw = (sp.isCat ? lerp(.16f, .52f, clampf(p.pupil, 0, 1)) : .78f), ph = sp.isCat ? lerp(.74f, .80f, p.pupil) : .82f;
            Decal pu = d; pu.c = d.at(lx, ly); pu.ex = d.ex * pw; pu.ey = d.ey * ph; blob(a, pu, neon ? Color::hex(0x07111f) : Color::hex(0x15101a));
            Decal h1 = d; h1.c = d.at(-.32f + lx * .5f, .42f + ly * .5f); h1.ex = d.ex * .31f; h1.ey = d.ey * .27f; blob(a, h1, {1, 1, 1, .97f});
            h1.c = d.at(.36f + lx * .5f, -.38f + ly * .5f); h1.ex = d.ex * .15f; h1.ey = d.ey * .13f; blob(a, h1, {1, 1, 1, .9f});
            plutovg_canvas_restore(cv);
            { float ty = std::min(1.f, std::max(1 - 1.75f * lid, -.7f) + .12f) + .06f, o = (float)s; V2 q[3] = {d.at(-o * 1.0f, ty - .62f), d.at(o * .1f, ty + .04f), d.at(o * 1.12f, ty - .62f)}; a.line(q, 3, 1.25f, lineC.alpha(fade)); V2 fl[2] = {q[2], d.at(o * 1.42f, ty - .34f)}; a.line(fl, 2, 1.0f, lineC.alpha(fade)); }   // upper lash with a flick at the outer corner
            if (p.brow != 0) { Decal b = D(s * .46f, .44f, 2.6f, 1); V2 q[2] = {b.at(-1, p.brow * -s * .8f), b.at(1, p.brow * s * .8f)}; a.line(q, 2, 1.2f, inner); }
        }
        // muzzle
        if (faceV > -.25f) {
            V3 tip = sn > .2f ? muzzle[1].p + hm(muzzle[1].r * .8f, 0, muzzle[1].r * .55f) : V3{};
            float mR = sn > .2f ? 0 : R; Decal n = sn > .2f ? decal(a, tip, 0, hm, 0, .25f, 2.5f, 1.8f) : decal(a, C, mR * 1.11f, hm, 0, -.27f, 1.85f, 1.35f);
            if (n.facing > .08f) {
                // mouth: two soft arcs under the nose, opening into a wedge
                float gap = sn > .2f ? 2.6f : 2.3f; Decal mo = sn > .2f ? decal(a, muzzle[1].p + hm(muzzle[1].r * .85f, 0, -muzzle[1].r * .30f), 0, hm, 0, -.1f, 1, 1) : decal(a, C, R * 1.1f, hm, 0, -.27f - gap / R, 1, 1);
                Color ml = neon ? sp.patch : mix(line, mc, .12f);
                if (p.mouth > .05f) {
                    float w = 1.9f + p.mouth * 1.6f, h = p.mouth * 5.6f; V2 q[12]; int c = 0; for (int i = 0; i < 12; i++) { float t = i * PI / 11; q[c++] = mo.at(-cosf(t) * w, .5f - sinf(t) * h); }
                    a.poly(q, 12, 1.1f * scale, mix(line, Color::hex(0x5a1522), .6f)); V2 g[8]; for (int i = 0; i < 8; i++) { float t = i * 2 * PI / 8; g[i] = mo.at(cosf(t) * w * .58f, .5f - h * .72f + sinf(t) * h * .22f); } a.poly(g, 8, .3f * scale, Color::hex(0xF08A93)); }
                else if (p.tongue > .05f) { V2 g[7]; for (int i = 0; i < 7; i++) { float t = i * PI / 6; g[i] = mo.at(-cosf(t) * 1.35f, -.5f - sinf(t) * 3.4f * p.tongue); } a.poly(g, 7, .7f * scale, Color::hex(0xF08A93)); }
                V2 stem[2] = {n.at(0, -.7f), mo.at(0, .4f)}; a.line(stem, 2, .8f, ml);
                for (int s = -1; s <= 1; s += 2) { V2 q[3] = {mo.at(0, .4f), mo.at(s * 1.55f, -1.05f + p.mouth), mo.at(s * 3.1f, .15f + p.mouth * .5f)}; a.line(q, 3, .95f, ml); }
                V2 t[7] = {n.at(-1, .55f), n.at(-.4f, .85f), n.at(.4f, .85f), n.at(1, .55f), n.at(.42f, -.55f), n.at(0, -.95f), n.at(-.42f, -.55f)}; a.poly(t, 7, .6f * scale, sp.nose);
                if (sp.isCat && scale > .45f) for (int w = -1; w <= 1; w += 2) for (int i = 0; i < 2; i++) { V3 b = C + hm(R * .80f, w * R * .46f, -R * .36f - i * 1.5f), e = b + hm(.5f, w * (10.5f - i * 1.5f), 1.8f - i * 3.4f); if (dot(norm(b - C), VIEW) < .05f) continue; V2 q[2] = {a.scr(b), a.scr(e)}; a.line(q, 2, .45f, darkCoat ? Color{1, 1, 1, .85f} : line.alpha(.65f)); }
            }
        }
    };

    // ---- depth-sorted fill pass ----
    struct Item { float d; int kind; } items[7] = {{tailD, 0}, {bodyD, 1}, {headD + (sk.head.y > sk.chest.y - 2 ? 6.f : -3.f), 2}, {legs[0].d, 3}, {legs[1].d, 4}, {legs[2].d, 5}, {legs[3].d, 6}};
    std::stable_sort(items, items + 7, [](const Item& x, const Item& y) { return x.d < y.d; });
    for (auto& it : items) {
        if (it.kind == 0) drawTail(); else if (it.kind == 1) drawBody(); else if (it.kind == 2) drawHead(); else drawLeg(legs[it.kind - 3]);
    }
    plutovg_canvas_restore(cv);
}
}  // namespace ace
