#pragma once
#include "gfx.h"
#include <random>
#include <deque>
namespace ace {
enum class Fxk { Ripple, Spark, Burst, Paws, Hearts, Sparkles, Electric, Embers, Snow, Leaves, Rainbow, Neon, Comet, Smoke, Water, Count };
constexpr int FX_COUNT = (int)Fxk::Count;
struct FxCfg { bool on = false; float intensity = 1, size = 1, duration = 1, density = 1, opacity = 1; Color color{1, 1, 1}; };
struct FxInfo { const char* id; const char* name; const char* when; bool click; uint32_t color; };
const FxInfo& fxInfo(int i);
class Effects {
public:
    void update(float dt, V2 pos, bool clicked, const FxCfg* cfg, float scale);
    // Pixel bounds of everything alive; false when there is nothing to draw.
    bool bounds(float& x, float& y, float& w, float& h) const;
    void draw(plutovg_canvas_t* c, V2 origin) const;
    size_t alive() const { return p_.size() + trail_.size(); }
    void clear() { p_.clear(); trail_.clear(); }
    static constexpr size_t MAX = 420;
private:
    struct P { Fxk k; V2 p, v; float age = 0, life = 1, size = 1, rot = 0, spin = 0, seed = 0, a = 1; Color c; };
    struct T { V2 p; float age; };
    float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng_); }
    void add(P p) { if (p_.size() < MAX) p_.push_back(p); }
    std::vector<P> p_; std::deque<T> trail_; std::mt19937 rng_{7}; V2 last_, lastPaw_; bool first_ = true; int pawSide_ = 0; float dist_ = 0, dir_ = 0; FxCfg tc_[3]; float scale_ = 1, clock_ = 0;
};
}  // namespace ace
