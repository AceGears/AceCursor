#include "app.h"
#include <cstring>
#include <filesystem>
namespace ace {
namespace fs = std::filesystem;
static fs::path U(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static std::string S(const fs::path& p) { auto u = p.u8string(); return {u.begin(), u.end()}; }
static std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
App::App(Host& h) : host(h), pet((uint32_t)std::random_device{}()) {}
App::~App() { if (dirtyIn_ >= 0) save(); }
void App::load() {
    Bytes b; std::string path = host.dataDir() + "/settings.json"; bool ok = false;
    for (auto& p : {path, path + ".bak"}) { if (!readFile(p, b) || b.empty()) continue; try { fromJson(nlohmann::json::parse(b.begin(), b.end()), s); ok = true; break; } catch (...) { say("Your settings file was damaged, so AceCursor used its backup."); } } (void)ok;
    std::error_code ec; for (auto& e : fs::directory_iterator(U(host.dataDir() + "/cursors"), ec)) { if (e.path().extension() != ".acecursor") continue; CursorPack p; std::string err; if (readFile(S(e.path()), b) && decodePack(b, p, err)) customs["custom:" + S(e.path().stem())] = std::move(p); }
    if (!item(s.look().cursor)) s.look().cursor = "marmalade"; pet.setSpecies(speciesIndex(s.look().character)); history_ = {s.look().cursor};
}
void App::save() { dirtyIn_ = -1; std::string t = toJson(s).dump(1, ' ', false, nlohmann::json::error_handler_t::replace), p = host.dataDir() + "/settings.json"; Bytes old; if (readFile(p, old) && old.size() > 2 && old.back() == '}') writeFileAtomic(p + ".bak", old); if (!writeFileAtomic(p, Bytes(t.begin(), t.end()))) say("AceCursor couldn't save your settings. Check that the disk isn't full."); }

bool App::petVisible() const { auto m = s.look().mode; return live() && (m == Mode::Character || m == Mode::Companion); }
bool App::tick(float dt, const Pointer& p, float dpi) {
    toastAge += dt; dpi_ = dpi; clock_ += dt; V2 was = ptr_; ptr_ = p.pos; if (dirtyIn_ >= 0 && (dirtyIn_ -= dt) < 0) save(); if (applyIn_ >= 0 && (applyIn_ -= dt) < 0) refresh(); cueWait_ -= dt; if (!live() || paused) { fx.clear(); return false; }
    auto& l = s.look(); bool click = p.leftDown || p.rightDown || p.doubleClick, busy = false;
    if (petVisible()) { Motion m = l.motion; m.size *= dpi; m.followDistance *= dpi; m.speed *= dpi; m.offset = m.offset * dpi; pet.update(dt, p, m, l.mode); auto c = pet.takeCue(); if (!c.empty()) cue(c); busy = true; }
    if (click && l.sound.on && !petVisible()) cue("click"); static const std::array<FxCfg, FX_COUNT> off{}; fx.update(dt, p.pos, click, (l.effects ? l.fx : off).data(), dpi * (l.motion.reducedMotion ? .6f : 1)); if (charm()) busy = busy || len(ptr_ - was) > .1f || l.mode == Mode::Animated; return busy || fx.alive();
}
int App::wantedFps() const {
    if (!live() || paused) return 5; auto& l = s.look(); int cap = l.fps; if (onBattery && s.batterySaver) cap = std::min(cap, 30); int f = petVisible() ? pet.suggestedFps(cap) : 10; if (fx.alive()) f = cap; if (charm()) f = std::max(f, cap); return f;
}
OverlayBox App::petBox() const { if (!petVisible() || stageHover) return {}; /* the preview scene has its own */ int l, t, w, h; Character::bounds(pet.scale(), l, t, w, h); V2 p = pet.pos(); return {true, (int)std::floor(p.x) + l, (int)std::floor(p.y) + t, w, h}; }
OverlayBox App::fxBox() const { float x, y, w, h; if (!live() || paused || !fx.bounds(x, y, w, h)) return {}; return {true, (int)x, (int)y, std::min(2400, (int)w), std::min(1600, (int)h)}; }
void App::drawPet(plutovg_canvas_t* c, const OverlayBox& b) const { V2 g = pet.pos() - V2{(float)b.x, (float)b.y}; pet.drawAt(c, g, pet.scale(), s.look().body); }
void App::drawFx(plutovg_canvas_t* c, const OverlayBox& b) const { fx.draw(c, {(float)b.x, (float)b.y}); }

bool App::charm() const { auto& l = s.look(); return live() && !paused && !host.systemCursorsSupported() && (l.mode == Mode::Static || l.mode == Mode::Animated || l.replaceCursor); }
OverlayBox App::charmBox() const { if (!charm() || stageHover) return {}; int z = (int)std::ceil(s.look().look.size * dpi_); return {true, (int)ptr_.x + (int)(12 * dpi_), (int)ptr_.y + (int)(14 * dpi_), z, z}; }
void App::drawCharm(plutovg_canvas_t* c) const { auto& l = s.look(); float z = l.look.size * dpi_; auto cu = customs.find(l.cursor); if (cu != customs.end() && !cu->second.roles.empty()) { auto& a = cu->second.roles.begin()->second; if (a.empty()) return; int tot = 0; for (auto& f : a.frames) tot += f.ms; int t = l.mode == Mode::Static ? 0 : (int)fmodf(clock_ * 1000 * l.look.speed, (float)tot); size_t i = 0; while (i + 1 < a.frames.size() && t >= a.frames[i].ms) t -= a.frames[i++].ms; Surface q; toSurface(a.frames[i].img, q); float k = z / std::max(a.w(), a.h()); plutovg_canvas_save(c); plutovg_canvas_scale(c, k, k); plutovg_canvas_set_texture(c, q.raw(), PLUTOVG_TEXTURE_TYPE_PLAIN, l.look.opacity, nullptr); plutovg_canvas_rect(c, 0, 0, (float)a.w(), (float)a.h()); plutovg_canvas_fill(c); plutovg_canvas_restore(c); return; } int i = styleIndex(l.cursor); if (i < 0) return; CursorLook k = l.look; k.animate = k.animate && l.mode != Mode::Static; drawCursor(c, cursorStyles()[i], k, Role::Normal, clock_, {0, 0}, z); }

std::vector<RoleFile> App::rolesFor(const Look& l, int px) {
    std::vector<RoleFile> v; CursorLook k = l.look; k.animate = k.animate && l.mode != Mode::Static; k.speed *= 1; std::string base = l.cursor; auto cu = customs.find(l.cursor); if (cu != customs.end()) base = cu->second.basedOn; int si = styleIndex(base); const CursorStyle& st = cursorStyles()[si < 0 ? styleIndex("paper") : si];
    for (int r = 0; r < ROLE_COUNT; r++) { if (cu != customs.end()) { auto it = cu->second.roles.find(r); if (it != cu->second.roles.end()) { Anim a = it->second; int W = a.w(), H = a.h(), M = std::max(W, H); int ox = (M - W) / 2, oy = (M - H) / 2; for (auto& f : a.frames) { if (W != H) f.img = cropped(f.img, -ox, -oy, M, M); f.img = resized(f.img, px, px); f.ms = std::max(17, (int)(f.ms / std::max(.1f, k.speed))); if (k.opacity < 1) for (size_t i = 3; i < f.img.px.size(); i += 4) f.img.px[i] = (uint8_t)(f.img.px[i] * k.opacity); } a.hotX = std::clamp((a.hotX + ox) * px / M, 0, px - 1); a.hotY = std::clamp((a.hotY + oy) * px / M, 0, px - 1); if (!k.animate) a.frames.resize(1); v.push_back({(Role)r, std::move(a)}); continue; } }
        CursorStyle q = st; if (l.mode == Mode::Character && r == (int)Role::Normal) { q = cursorStyles()[styleIndex("dot")]; q.fill = q.fill2 = q.accent = s.accent; } v.push_back({(Role)r, renderRole(q, k, (Role)r, px, 20)}); }
    return v;
}
void App::refresh() {
    applyIn_ = -1; auto& l = s.look(); pet.setSpecies(speciesIndex(l.character)); bool want = live() && host.systemCursorsSupported() && (l.mode == Mode::Static || l.mode == Mode::Animated || l.mode == Mode::Character || l.replaceCursor);
    if (want) { cursorPx = std::clamp((int)std::lround(l.look.size * dpi_), 16, 256); lastApplied = host.applySystemCursors(rolesFor(l, cursorPx)); applied_ = lastApplied > 0; if (!applied_) say("The system refused the new cursors, so your normal ones are still in place."); } else if (applied_) { host.restoreSystemCursors(); applied_ = false; }
}
void App::setEnabled(bool on) { s.enabled = on; if (on) safeMode = false; refresh(); saveSoon(); }
void App::restoreDefaults() { s.enabled = false; host.restoreSystemCursors(); applied_ = false; fx.clear(); say("Your normal cursor is back. Turn AceCursor on again whenever you like."); saveSoon(); }
void App::setMode(Mode m) { s.look().mode = m; if (!s.enabled) s.enabled = true; refresh(); saveSoon(); }
void App::useItem(const std::string& id) {
    auto* it = item(id); if (!it) return; auto& l = s.look(); if (it->kind == Item::CharacterC) { l.character = id; if (l.mode != Mode::Character) l.mode = Mode::Companion; } else { if (history_.empty() || history_.back() != id) history_.push_back(id); if (history_.size() > 50) history_.erase(history_.begin()); l.cursor = id; if (l.mode == Mode::Companion) l.replaceCursor = true; else if (l.mode != Mode::Character) l.mode = it->kind == Item::StaticC ? Mode::Static : Mode::Animated; }
    std::erase(s.recents, id); s.recents.insert(s.recents.begin(), id); if (s.recents.size() > 24) s.recents.resize(24); s.enabled = true; safeMode = false; refresh(); saveSoon(); say(it->name + (it->kind == Item::CharacterC ? " is on your desktop." : host.systemCursorsSupported() ? " is now your cursor." : " now rides beside your pointer."));
}
void App::previous() { if (history_.size() < 2) { say("There's no earlier cursor to go back to yet."); return; } history_.pop_back(); std::string id = history_.back(); history_.pop_back(); useItem(id); }
void App::nextCharacter() { int n = (int)allSpecies().size(); useItem(allSpecies()[(speciesIndex(s.look().character) + 1) % n].id); }
void App::setProfile(int i) { if (i < 0 || i >= (int)s.profiles.size() || i == s.active) return; s.active = i; refresh(); saveSoon(); }
void App::foregroundApp(const std::string& n) {
    if (n.empty()) return; activeApp = n; std::string l = lower(n); bool ex = false; for (auto& e : s.excluded) if (lower(e) == l) ex = true; bool change = ex != excluded_; excluded_ = ex; int want = s.active;
    if (s.autoSwitch && !ex) { want = 0; for (size_t i = 1; i < s.profiles.size(); i++) for (auto& a : s.profiles[i].apps) if (lower(a) == l) want = (int)i; bool any = false; for (size_t i = 1; i < s.profiles.size(); i++) any |= !s.profiles[i].apps.empty(); if (!any) want = s.active; } if (want != s.active) { s.active = want; saveSoon(); change = true; } if (change) refresh();
}
void App::setSuspended(bool on, const std::string& why) { if (on == suspended) return; suspended = on; suspendedWhy = why; refresh(); }
bool App::favorite(const std::string& id) const { return std::find(s.favorites.begin(), s.favorites.end(), id) != s.favorites.end(); }
void App::toggleFavorite(const std::string& id) { if (favorite(id)) std::erase(s.favorites, id); else s.favorites.push_back(id); saveSoon(); }
void App::cue(const std::string& c, bool force) {
    auto& q = s.look().sound; if (!force && (!q.on || cueWait_ > 0)) return; bool tap = c == "tap" || c == "click"; if (!force && !tap && std::uniform_real_distribution<float>(0, 1)(rng_) > q.frequency) return; float v = q.master * (tap ? (c == "tap" ? q.taps : q.click) : c == "purr" || c == "sleep" ? q.purr : q.voice); if (v < .01f) return; auto& sp = allSpecies()[pet.species()]; float p = sp.isCat ? 1 : .8f; p *= 1.1f / std::sqrt(sp.headSize * sp.bodyFat); if (!strcmp(sp.id, "ginger-kitten")) p = 1.4f; host.playWav(synthCue(c, p, v, cueSeed_++)); cueWait_ = tap ? .09f : lerp(14, 3, q.frequency);
}
const std::vector<Item>& App::items() {
    if (items_.empty()) { for (size_t i = 0; i < cursorStyles().size(); i++) { auto& c = cursorStyles()[i]; Item t{c.id, c.name, c.fx == Fx::None ? Item::StaticC : Item::AnimatedC, {}, (int)i}; for (auto q : c.cats) t.cats.push_back(q); items_.push_back(t); } for (size_t i = 0; i < allSpecies().size(); i++) { auto& c = allSpecies()[i]; items_.push_back({c.id, c.name, Item::CharacterC, {"characters", "animals"}, (int)i}); } for (auto& [id, p] : customs) { bool imp = p.settings.count("imported"); items_.push_back({id, p.name, Item::CustomC, {imp ? "imported" : "custom"}, -1}); } } return items_;
}
const Item* App::item(const std::string& id) { for (auto& i : items()) if (i.id == id) return &i; return nullptr; }
std::string App::addCustom(const CursorPack& p, const std::string& rep) {
    std::string base; for (char c : p.name) if (isalnum((unsigned char)c)) base += (char)tolower(c); else if (!base.empty() && base.back() != '-') base += '-'; while (!base.empty() && base.back() == '-') base.pop_back(); if (base.empty()) base = "cursor"; base = base.substr(0, 40); std::string id = rep; if (id.empty() || !customs.count(id)) { id = "custom:" + base; for (int n = 2; customs.count(id); n++) id = "custom:" + base + "-" + std::to_string(n); }
    if (!writeFileAtomic(host.dataDir() + "/cursors/" + id.substr(7) + ".acecursor", encodePack(p))) { say("AceCursor couldn't save that cursor. Check that the disk isn't full."); return {}; } customs[id] = p; itemsChanged(); return id;
}
bool App::removeCustom(const std::string& id) { if (!customs.count(id)) return false; std::error_code ec; fs::remove(U(host.dataDir() + "/cursors/" + id.substr(7) + ".acecursor"), ec); customs.erase(id); std::erase(s.favorites, id); std::erase(s.recents, id); std::erase(history_, id); for (auto& [k, v] : s.collections) std::erase(v, id); for (auto& p : s.profiles) if (p.look.cursor == id) p.look.cursor = "marmalade"; itemsChanged(); refresh(); saveSoon(); return true; }
bool App::importBytes(const Bytes& b, const std::string& name, std::string& err, std::string* out) {
    CursorPack p; if (b.size() > 4 && b[0] == 'P' && b[1] == 'K') { if (!decodePack(b, p, err)) return false; } else { Anim a; if (!decodeAny(b, a, err)) return false; if (std::max(a.w(), a.h()) > 256) { float k = 256.f / std::max(a.w(), a.h()); int w = std::max(1, (int)(a.w() * k)), h = std::max(1, (int)(a.h() * k)); a.hotX = (int)(a.hotX * k); a.hotY = (int)(a.hotY * k); for (auto& f : a.frames) f.img = resized(f.img, w, h); } p.name = name; p.basedOn = "paper"; p.roles[0] = std::move(a); } p.settings["imported"] = 1; std::string id = addCustom(p); if (id.empty()) { err = toast; return false; } if (out) *out = id; return true;
}
bool App::importFile(const std::string& path, std::string& err, std::string* id) { Bytes b; if (!readFile(path, b)) { err = "AceCursor couldn't open that file."; return false; } return importBytes(b, S(U(path).stem()), err, id); }
CursorPack App::packFor(const std::string& id, int px) { if (auto c = customs.find(id); c != customs.end()) return c->second; CursorPack p; auto* it = item(id); if (!it) return p; p.name = it->name; p.author = "AceCursor"; Look l = s.look(); l.cursor = id; l.mode = Mode::Animated; for (auto& r : rolesFor(l, px)) p.roles[(int)r.role] = std::move(r.art); return p; }
}  // namespace ace
