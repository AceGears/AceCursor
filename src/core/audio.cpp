#include "audio.h"
#include <random>
namespace ace {
Bytes synthCue(const std::string& cue, float pitch, float vol, uint32_t seed) {
    const int SR = 32000; std::mt19937 g(seed); std::uniform_real_distribution<float> R(-1, 1); float len = cue == "meow" ? .52f : cue == "purr" ? 1.5f : cue == "chirp" ? .24f : cue == "sleep" ? 1.7f : cue == "click" ? .03f : .09f; int n = (int)(len * SR); std::vector<float> s(n);
    float vary = 1 + R(g) * .06f; pitch *= vary; float ph = 0, lp = 0, lp2 = 0; struct Res { float y1 = 0, y2 = 0; float run(float x, float f, float bw, float sr) { float r = std::exp(-PI * bw / sr), a = 2 * r * cosf(2 * PI * f / sr); float y = x * (1 - r) + a * y1 - r * r * y2; y2 = y1; y1 = y; return y; } } f1, f2, f3;
    for (int i = 0; i < n; i++) { float t = (float)i / SR, u = t / len, v = 0;
        if (cue == "meow" || cue == "chirp") { bool m = cue == "meow"; float f = m ? pitch * (u < .3f ? lerp(430, 640, smooth(u / .3f)) : lerp(640, 390, smooth((u - .3f) / .7f))) : pitch * (lerp(520, 980, u) + 60 * sinf(t * 2 * PI * 32)); f *= 1 + .012f * sinf(t * 2 * PI * 6); ph += f / SR; ph -= std::floor(ph); float src = (ph < .42f ? sinf(ph / .42f * PI) : 0) - .27f + R(g) * .015f; float o = m ? smooth(clampf(u * 3, 0, 1)) * (1 - smooth(clampf((u - .55f) / .45f, 0, 1)) * .75f) : .5f; v = f1.run(src, lerp(420, 1050, o) * std::sqrt(pitch), 110, SR) * 3 + f2.run(src, lerp(2300, 1550, o) * std::sqrt(pitch), 170, SR) * 2.2f + f3.run(src, 3300, 260, SR) * .7f; v *= smooth(clampf(u * 9, 0, 1)) * (1 - smooth(clampf((u - .62f) / .38f, 0, 1))) * .8f; }
        else if (cue == "purr") { float in = std::fabs(sinf(t * PI / .75f)); float pulse = std::pow(std::max(0.f, sinf(2 * PI * 25 * pitch * t)), 3.f); lp += .10f * (R(g) - lp); lp2 += .16f * (lp - lp2); v = lp2 * pulse * (0.45f + .55f * in) * 7.5f * std::min({1.f, u * 8, (1 - u) * 6}); }
        else if (cue == "sleep") { lp += .055f * (R(g) - lp); lp2 += .055f * (lp - lp2); float e = u < .42f ? sinf(u / .42f * PI) * .8f : u > .52f ? sinf((u - .52f) / .48f * PI) : 0; v = lp2 * e * 4.5f; }
        else if (cue == "tap") { float e = std::exp(-t * 58); v = sinf(2 * PI * (150 + 130 * std::exp(-t * 70)) * pitch * t) * e * .85f + R(g) * std::exp(-t * 210) * .25f; }
        else { float e = std::exp(-t * 330); v = (sinf(2 * PI * 2100 * t) * .4f + R(g) * .35f) * e; } s[i] = v; }
    Bytes b; auto w = [&](const void* p, size_t k) { auto q = (const uint8_t*)p; b.insert(b.end(), q, q + k); }; auto u32 = [&](uint32_t v) { w(&v, 4); }; auto u16 = [&](uint16_t v) { w(&v, 2); }; w("RIFF", 4); u32(36 + n * 2); w("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32(SR); u32(SR * 2); u16(2); u16(16); w("data", 4); u32(n * 2); for (float v : s) { int16_t q = (int16_t)(std::tanh(v) * clampf(vol, 0, 1) * 26000); w(&q, 2); } return b;
}
}  // namespace ace
