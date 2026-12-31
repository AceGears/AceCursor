// Windows layer: overlays, system cursors, tray, hotkeys, recovery.
// Nothing here hooks or injects into other processes.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include "ui/window.h"
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wtsapi32.h>
#include <filesystem>
#include <set>
using namespace ace;

namespace {
std::wstring W(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n); return w; }
std::string N(const wchar_t* p, int len = -1) { if (len < 0) len = (int)wcslen(p); int n = WideCharToMultiByte(CP_UTF8, 0, p, len, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, p, len, s.data(), n, nullptr, nullptr); return s; }
constexpr UINT WM_TRAY = WM_APP + 1, WM_SHOW = WM_APP + 2; const wchar_t* CLS = L"AceCursorMain"; const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
HWND g_main = nullptr, g_msg = nullptr; std::wstring g_marker;

void restoreCursors() {   // the registry was never changed, so this always returns the user's own set
    SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0); if (!g_marker.empty()) DeleteFileW(g_marker.c_str());
}
LONG WINAPI onCrash(EXCEPTION_POINTERS*) { restoreCursors(); return EXCEPTION_CONTINUE_SEARCH; }

class Overlay {           // one per-pixel-alpha, click-through, always-on-top window
public:
    void create(HINSTANCE h) { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = h; c.lpszClassName = L"AceCursorOverlay"; RegisterClassW(&c); hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"AceCursorOverlay", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, h, nullptr); dc_ = CreateCompatibleDC(nullptr); }
    template <class F> void show(const OverlayBox& b, F draw) {
        if (!b.visible || b.w < 1 || b.h < 1) { hide(); return; }
        if (b.w > cw_ || b.h > ch_ || (long long)cw_ * ch_ > 4LL * b.w * b.h + 250000) alloc(std::max(64, (b.w + 63) / 64 * 64), std::max(64, (b.h + 63) / 64 * 64)); if (!bits_) return;
        for (int y = 0; y < b.h; y++) memset(bits_ + (size_t)y * cw_ * 4, 0, (size_t)b.w * 4); plutovg_canvas_reset_matrix(s_.canvas()); draw(s_.canvas()); GdiFlush();
        POINT p{b.x, b.y}, z{0, 0}; SIZE sz{b.w, b.h}; BLENDFUNCTION f{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; UpdateLayeredWindow(hwnd_, nullptr, &p, &sz, dc_, &z, 0, &f, ULW_ALPHA);
        if (!on_) { ShowWindow(hwnd_, SW_SHOWNOACTIVATE); on_ = true; } if (++n_ % 120 == 1) SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    }
    void hide() { if (on_) { ShowWindow(hwnd_, SW_HIDE); on_ = false; n_ = 0; } }
private:
    void alloc(int w, int h) { s_.release(); if (bmp_) { SelectObject(dc_, old_); DeleteObject(bmp_); } BITMAPINFO i{}; i.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; bits_ = nullptr; bmp_ = CreateDIBSection(dc_, &i, DIB_RGB_COLORS, (void**)&bits_, nullptr, 0); if (!bmp_ || !bits_) { bits_ = nullptr; cw_ = ch_ = 0; return; } old_ = SelectObject(dc_, bmp_); cw_ = w; ch_ = h; s_.wrap(bits_, w, h, w * 4); }
    HWND hwnd_ = nullptr; HDC dc_ = nullptr; HBITMAP bmp_ = nullptr; HGDIOBJ old_ = nullptr; uint8_t* bits_ = nullptr; int cw_ = 0, ch_ = 0, n_ = 0; bool on_ = false; Surface s_;
};

class WinHost : public Host {
public:
    std::string dir; Bytes wav; App* app = nullptr;
    WinHost() { wchar_t e[MAX_PATH]; if (GetEnvironmentVariableW(L"ACECURSOR_DATA", e, MAX_PATH)) dir = N(e); else { PWSTR p = nullptr; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) dir = N(p) + "\\AceCursor"; CoTaskMemFree(p); } std::error_code ec; std::filesystem::create_directories(W(dir + "\\cache"), ec); g_marker = W(dir + "\\cursors.active"); }
    std::string systemCursorNote() const override { return "Windows lets AceCursor replace its standard pointers in every app. Some apps and games draw their own pointer, and those are left alone. Handwriting, location and person pointers can only be replaced on versions of Windows that allow it."; }
    int applySystemCursors(const std::vector<RoleFile>& roles) override {
        static const int ID[] = {32512, 32651, 32650, 32514, 32515, 32513, 32631, 32648, 32645, 32644, 32642, 32643, 32646, 32649, 32516, 32671, 32672}; { HANDLE h = CreateFileW(g_marker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h != INVALID_HANDLE_VALUE) CloseHandle(h); } int ok = 0;
        for (auto& r : roles) { if (r.art.empty()) continue; bool an = r.art.frames.size() > 1; int px = r.art.w(); std::string f = dir + "\\cache\\" + roleId(r.role) + (an ? ".ani" : ".cur"); Bytes b = an ? encodeAni(r.art, {px}) : encodeCur({r.art.frames[0].img}, (float)r.art.hotX / px, (float)r.art.hotY / px); if (!writeFileAtomic(f, b)) continue; HCURSOR c = (HCURSOR)LoadImageW(nullptr, W(f).c_str(), IMAGE_CURSOR, px, px, LR_LOADFROMFILE); if (c && SetSystemCursor(c, ID[(int)r.role])) ok++; else if (c) DestroyCursor(c); }
        if (!ok) restoreCursors(); return ok;
    }
    void restoreSystemCursors() override { restoreCursors(); }
    void playWav(const Bytes& b) override { PlaySoundW(nullptr, nullptr, 0); wav = b; PlaySoundW((LPCWSTR)wav.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }
    static std::wstring filter(const std::vector<FileFilter>& v) { std::wstring s; for (auto& f : v) { s += W(f.name); s += L'\0'; s += W(f.patterns); s += L'\0'; } s += L'\0'; return s; }
    std::vector<std::string> openFiles(const std::vector<FileFilter>& f, bool multi) { std::vector<wchar_t> b(65536); std::wstring fl = filter(f); OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = g_main; o.lpstrFilter = fl.c_str(); o.lpstrFile = b.data(); o.nMaxFile = (DWORD)b.size(); o.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | (multi ? OFN_ALLOWMULTISELECT : 0); std::vector<std::string> r; if (!GetOpenFileNameW(&o)) return r; std::wstring d = b.data(); const wchar_t* p = b.data() + d.size() + 1; if (!*p) r.push_back(N(d.c_str())); for (; *p; p += wcslen(p) + 1) r.push_back(N((d + L"\\" + p).c_str())); return r; }
    std::string openFile(const std::vector<FileFilter>& f) override { auto v = openFiles(f, false); return v.empty() ? "" : v[0]; } std::vector<std::string> openFiles(const std::vector<FileFilter>& f) override { return openFiles(f, true); }
    std::string saveFile(const std::string& name, const std::vector<FileFilter>& f) override { std::wstring n = W(name); for (auto& c : n) if (wcschr(L"\\/:*?\"<>|", c)) c = L'-'; std::vector<wchar_t> b(4096); wcsncpy(b.data(), n.c_str(), 200); std::wstring fl = filter(f); OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = g_main; o.lpstrFilter = fl.c_str(); o.lpstrFile = b.data(); o.nMaxFile = 4096; o.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST; if (!GetSaveFileNameW(&o)) return ""; std::string r = N(b.data()), ext = f[std::clamp((int)o.nFilterIndex - 1, 0, (int)f.size() - 1)].patterns.substr(1); if (r.size() < ext.size() || r.compare(r.size() - ext.size(), ext.size(), ext)) r += ext; return r; }
    static std::string exeOf(HWND h) { DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (!pid) return ""; HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!p) return ""; wchar_t b[1024]; DWORD n = 1024; std::string r; if (QueryFullProcessImageNameW(p, 0, b, &n)) { std::wstring s(b, n); r = N(s.substr(s.find_last_of(L'\\') + 1).c_str()); } CloseHandle(p); return r; }
    std::vector<std::string> runningApps() override { std::set<std::string> s; EnumWindows([](HWND h, LPARAM l) -> BOOL { if (IsWindowVisible(h) && GetWindowTextLengthW(h) > 0 && !(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) { auto n = exeOf(h); if (!n.empty() && _stricmp(n.c_str(), "AceCursor.exe")) ((std::set<std::string>*)l)->insert(n); } return TRUE; }, (LPARAM)&s); return {s.begin(), s.end()}; }
    bool setAutostart(bool on) override { HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr)) return false; LSTATUS r; if (on) { wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); std::wstring v = L"\"" + std::wstring(p) + L"\" --hidden"; r = RegSetValueExW(k, L"AceCursor", 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)(v.size() + 1) * 2); } else { r = RegDeleteValueW(k, L"AceCursor"); if (r == ERROR_FILE_NOT_FOUND) r = 0; } RegCloseKey(k); return r == 0; }
    bool systemDark() const override { DWORD v = 1, n = 4; RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n); return v == 0; }
    std::string dataDir() const override { return dir; }
    void hotkeysChanged() override { auto& s = app->s; const Hotkey* k[] = {&s.keyRestore, &s.keyToggle, &s.keyPause, &s.keyNext}; bool bad = false; for (int i = 0; i < 4; i++) { UnregisterHotKey(g_msg, i + 1); UINT m = MOD_NOREPEAT; if (k[i]->mods & 1) m |= MOD_CONTROL; if (k[i]->mods & 2) m |= MOD_ALT; if (k[i]->mods & 4) m |= MOD_SHIFT; if (k[i]->mods & 8) m |= MOD_WIN; if (k[i]->key && !RegisterHotKey(g_msg, i + 1, m, k[i]->key)) bad = true; } if (bad) app->say("Another program already uses one of your shortcuts. Change it in Settings."); }
};

struct State {
    WinHost host; App app{host}; std::unique_ptr<MainWindow> win; Surface surf; Input in; Overlay pet, fx; Pointer ptr; bool dirty = true, quit = false, tracking = false, locked = false; NOTIFYICONDATAW nid{}; UINT taskbarMsg = 0; LONGLONG lastDown = 0; POINT lastDownAt{}; std::vector<BYTE> raw; float dpi = 1; std::string pendingFg; double checkIn = 0;
};
State* S = nullptr;

float dpiAt(POINT p) { static auto fn = (HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*))GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor"); UINT x = 96, y = 96; if (fn) fn(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), 0, &x, &y); return x / 96.f; }
void onButtons(USHORT f, USHORT data) {
    auto& p = S->ptr; bool sw = GetSystemMetrics(SM_SWAPBUTTON) != 0; auto L = [&](bool d) { p.left = d; if (d) { LARGE_INTEGER t, q; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&q); POINT c; GetCursorPos(&c); double ms = (t.QuadPart - S->lastDown) * 1000.0 / q.QuadPart; if (S->lastDown && ms < GetDoubleClickTime() && std::abs(c.x - S->lastDownAt.x) <= GetSystemMetrics(SM_CXDOUBLECLK) && std::abs(c.y - S->lastDownAt.y) <= GetSystemMetrics(SM_CYDOUBLECLK)) { p.doubleClick++; S->lastDown = 0; } else { p.leftDown++; S->lastDown = t.QuadPart; } S->lastDownAt = c; } }; auto R = [&](bool d) { p.right = d; if (d) p.rightDown++; };
    if (f & RI_MOUSE_LEFT_BUTTON_DOWN) sw ? R(true) : L(true); if (f & RI_MOUSE_LEFT_BUTTON_UP) sw ? R(false) : L(false); if (f & RI_MOUSE_RIGHT_BUTTON_DOWN) sw ? L(true) : R(true); if (f & RI_MOUSE_RIGHT_BUTTON_UP) sw ? L(false) : R(false); if (f & RI_MOUSE_MIDDLE_BUTTON_DOWN) { p.middle = true; p.middleDown++; } if (f & RI_MOUSE_MIDDLE_BUTTON_UP) p.middle = false; if (f & RI_MOUSE_WHEEL) p.wheel += (SHORT)data / 120.f;
}
void drainRaw() { // mice report up to 8000 times a second; read them in bulk once per frame
    for (;;) { UINT n = 0; if (GetRawInputBuffer(nullptr, &n, sizeof(RAWINPUTHEADER)) || !n) return; n *= 64; if (S->raw.size() < n) S->raw.resize(n); n = (UINT)S->raw.size(); UINT c = GetRawInputBuffer((RAWINPUT*)S->raw.data(), &n, sizeof(RAWINPUTHEADER)); if (!c || c == (UINT)-1) return; auto r = (RAWINPUT*)S->raw.data(); for (UINT i = 0; i < c; i++) { if (r->header.dwType == RIM_TYPEMOUSE && r->data.mouse.usButtonFlags) onButtons(r->data.mouse.usButtonFlags, r->data.mouse.usButtonData); r = (RAWINPUT*)(((ULONG_PTR)r + r->header.dwSize + sizeof(void*) - 1) & ~(ULONG_PTR)(sizeof(void*) - 1)); } }
}
void tray(DWORD op) { auto& n = S->nid; n.cbSize = sizeof n; n.hWnd = g_msg; n.uID = 1; n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP; n.uCallbackMessage = WM_TRAY; if (!n.hIcon) n.hIcon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0); auto& a = S->app; std::wstring t = L"AceCursor: " + std::wstring(!a.s.enabled ? L"off" : a.paused ? L"paused" : a.suspended ? L"waiting" : L"on"); wcsncpy(n.szTip, t.c_str(), 127); if (Shell_NotifyIconW(op, &n) && op == NIM_ADD) { n.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIconW(NIM_SETVERSION, &n); } }
void showMain() { ShowWindow(g_main, IsIconic(g_main) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(g_main); S->dirty = true; }
void trayMenu(POINT at) {
    auto& a = S->app; auto& l = a.s.look(); HMENU m = CreatePopupMenu(); auto sub = [&](const wchar_t* t) { HMENU h = CreatePopupMenu(); AppendMenuW(m, MF_POPUP, (UINT_PTR)h, t); return h; }; auto add = [](HMENU h, UINT id, const std::string& t, bool on = false, bool en = true) { std::string e; for (char c : t) { e += c; if (c == '&') e += c; } AppendMenuW(h, MF_STRING | (on ? MF_CHECKED : 0) | (en ? 0 : MF_GRAYED), id, W(e).c_str()); }; add(m, 1, "Open AceCursor"); SetMenuDefaultItem(m, 1, FALSE); AppendMenuW(m, MF_SEPARATOR, 0, nullptr); add(m, 2, "Custom cursors on", a.s.enabled); add(m, 3, "Pause animation", a.paused, a.s.enabled); AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    HMENU mo = sub(L"Mode"); const char* mn[] = {"Static cursor", "Animated cursor", "Character cursor", "Desktop companion"}; for (int i = 0; i < 4; i++) add(mo, 10 + i, mn[i], (int)l.mode == i); auto items = a.items(); HMENU c1 = sub(L"Cursor"), c2 = sub(L"Character"), fv = sub(L"Favorites"); for (size_t i = 0; i < items.size(); i++) { bool ch = items[i].kind == Item::CharacterC; add(ch ? c2 : c1, 1000 + (UINT)i, items[i].name, ch ? l.character == items[i].id : l.cursor == items[i].id); if (a.favorite(items[i].id)) add(fv, 1000 + (UINT)i, items[i].name); } if (!GetMenuItemCount(fv)) add(fv, 0, "None yet", false, false); HMENU sz = sub(L"Size"); int pz[] = {24, 32, 48, 64, 96}; for (int i = 0; i < 5; i++) add(sz, 20 + i, std::to_string(pz[i]) + " px cursor", (int)l.look.size == pz[i]); AppendMenuW(sz, MF_SEPARATOR, 0, nullptr); const char* cz[] = {"Small character", "Medium character", "Large character", "Huge character"}; float cv[] = {.7f, 1, 1.5f, 2.2f}; for (int i = 0; i < 4; i++) add(sz, 30 + i, cz[i], std::fabs(l.motion.size - cv[i]) < .05f); HMENU pr = sub(L"Profile"); for (size_t i = 0; i < a.s.profiles.size() && i < 90; i++) add(pr, 100 + (UINT)i, a.s.profiles[i].name, (int)i == a.s.active); add(m, 4, "Visual effects", l.effects); add(m, 5, "Sounds", l.sound.on); AppendMenuW(m, MF_SEPARATOR, 0, nullptr); add(m, 6, "Restore my normal cursor"); add(m, 7, "Settings"); add(m, 8, "Exit");
    SetForegroundWindow(g_msg); UINT id = (UINT)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, at.x, at.y, 0, g_msg, nullptr); PostMessageW(g_msg, WM_NULL, 0, 0); DestroyMenu(m); S->dirty = true;
    switch (id) { case 0: return; case 1: showMain(); break; case 2: a.setEnabled(!a.s.enabled); break; case 3: a.paused = !a.paused; break; case 4: l.effects = !l.effects; a.saveSoon(); break; case 5: l.sound.on = !l.sound.on; a.saveSoon(); break; case 6: a.restoreDefaults(); break; case 7: S->win->go(Page::Settings); showMain(); break; case 8: S->quit = true; break; default: if (id >= 1000) a.useItem(items[id - 1000].id); else if (id >= 100) a.setProfile(id - 100); else if (id >= 30) { l.motion.size = cv[id - 30]; a.saveSoon(); } else if (id >= 20) { l.look.size = (float)pz[id - 20]; a.refresh(); a.saveSoon(); } else if (id >= 10) a.setMode((Mode)(id - 10)); } tray(NIM_MODIFY);
}
void checkForeground() {
    HWND h = GetForegroundWindow(); std::string n = h ? WinHost::exeOf(h) : ""; if (!n.empty() && _stricmp(n.c_str(), "AceCursor.exe")) S->app.foregroundApp(n); bool full = false; if (S->app.s.pauseFullscreen && h && h != g_main) { QUERY_USER_NOTIFICATION_STATE q; if (SUCCEEDED(SHQueryUserNotificationState(&q)) && (q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE)) full = true; wchar_t c[64] = L""; GetClassNameW(h, c, 64); RECT r; MONITORINFO mi{sizeof mi}; if (!full && wcscmp(c, L"Progman") && wcscmp(c, L"WorkerW") && wcscmp(c, L"Shell_TrayWnd") && wcscmp(c, L"#32769") && wcsncmp(c, L"Windows.UI.Core", 15) && wcscmp(c, L"XamlExplorerHostIslandWindow") && GetWindowRect(h, &r) && GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi) && EqualRect(&r, &mi.rcMonitor) && !(GetWindowLongW(h, GWL_STYLE) & WS_CAPTION)) full = true; }
    S->app.setSuspended(S->locked || full, S->locked ? "Paused while locked" : "Paused for a full-screen app"); SYSTEM_POWER_STATUS ps; S->app.onBattery = GetSystemPowerStatus(&ps) && ps.ACLineStatus == 0;
}
void CALLBACK onForeground(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) { S->checkIn = 0; }
int vk(WPARAM w) { switch (w) { case VK_BACK: return K_BACK; case VK_RETURN: return K_ENTER; case VK_ESCAPE: return K_ESC; case VK_TAB: return K_TAB; case VK_LEFT: return K_LEFT; case VK_RIGHT: return K_RIGHT; case VK_UP: return K_UP; case VK_DOWN: return K_DOWN; case VK_DELETE: return K_DEL; case VK_HOME: return K_HOME; case VK_END: return K_END; default: return 0; } }

LRESULT CALLBACK msgProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (!S) return DefWindowProcW(h, m, w, l); auto& a = S->app; if (m == S->taskbarMsg && m) { tray(NIM_ADD); return 0; }
    switch (m) {
        case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && r.data.mouse.usButtonFlags) onButtons(r.data.mouse.usButtonFlags, r.data.mouse.usButtonData); break; }
        case WM_TRAY: if (LOWORD(l) == WM_CONTEXTMENU || LOWORD(l) == WM_RBUTTONUP) { POINT p; GetCursorPos(&p); trayMenu(p); } else if (LOWORD(l) == NIN_SELECT || LOWORD(l) == WM_LBUTTONUP) showMain(); return 0;
        case WM_HOTKEY: if (w == 1) { a.restoreDefaults(); restoreCursors(); } if (w == 2) a.setEnabled(!a.s.enabled); if (w == 3) a.paused = !a.paused; if (w == 4) a.nextCharacter(); tray(NIM_MODIFY); S->dirty = true; return 0;
        case WM_WTSSESSION_CHANGE: if (w == WTS_SESSION_LOCK) S->locked = true; if (w == WTS_SESSION_UNLOCK) S->locked = false; S->checkIn = 0; return 0;
        case WM_ENDSESSION: if (w) { restoreCursors(); a.save(); } return 0;
    } return DefWindowProcW(h, m, w, l);
}
LRESULT CALLBACK mainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (!S || !S->win) return DefWindowProcW(h, m, w, l); auto& in = S->in; auto at = [&](LPARAM p) { in.mouse = {GET_X_LPARAM(p) / S->dpi, GET_Y_LPARAM(p) / S->dpi}; S->dirty = true; };
    switch (m) {
        case WM_CLOSE: ShowWindow(h, SW_HIDE); if (!S->app.s.seenIntro) { S->app.s.seenIntro = true; S->app.saveSoon(); auto n = S->nid; n.uFlags = NIF_INFO; wcscpy(n.szInfoTitle, L"AceCursor is still running"); wcscpy(n.szInfo, L"Find it here in the tray. Right-click for quick controls or to exit."); n.dwInfoFlags = NIIF_NONE; Shell_NotifyIconW(NIM_MODIFY, &n); } S->surf.release(); return 0;
        case WM_ERASEBKGND: return 1; case WM_PAINT: { PAINTSTRUCT p; BeginPaint(h, &p); EndPaint(h, &p); S->dirty = true; return 0; } case WM_SIZE: S->dirty = true; return 0;
        case WM_GETMINMAXINFO: { auto i = (MINMAXINFO*)l; RECT r{0, 0, (LONG)(980 * S->dpi), (LONG)(660 * S->dpi)}; AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0); i->ptMinTrackSize = {r.right - r.left, r.bottom - r.top}; return 0; }
        case WM_DPICHANGED: { S->dpi = LOWORD(w) / 96.f; auto r = (RECT*)l; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); S->dirty = true; return 0; }
        case WM_DISPLAYCHANGE: S->app.refreshSoon(); break; case WM_SETTINGCHANGE: S->dirty = true; break; case WM_POWERBROADCAST: if (w == PBT_APMRESUMEAUTOMATIC) S->app.refreshSoon(); break;
        case WM_MOUSEMOVE: at(l); if (!S->tracking) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); S->tracking = true; } return 0; case WM_MOUSELEAVE: S->tracking = false; if (!in.down) in.mouse = {-1, -1}; S->dirty = true; return 0;
        case WM_LBUTTONDBLCLK: in.dbl = true; [[fallthrough]]; case WM_LBUTTONDOWN: at(l); in.pressed = in.down = true; SetCapture(h); return 0; case WM_LBUTTONUP: at(l); in.released = true; in.down = false; ReleaseCapture(); return 0; case WM_CAPTURECHANGED: if (in.down) in.released = true, in.down = false; S->dirty = true; return 0; case WM_RBUTTONDOWN: at(l); in.right = true; return 0; case WM_MOUSEWHEEL: in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120.f; S->dirty = true; return 0;
        case WM_CHAR: { static wchar_t hi = 0; wchar_t c = (wchar_t)w; if (IS_HIGH_SURROGATE(c)) { hi = c; return 0; } if (c >= 32 && c != 127 && !(GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0)) { wchar_t b[2] = {hi, c}; in.text += IS_LOW_SURROGATE(c) && hi ? N(b, 2) : N(&c, 1); } hi = 0; S->dirty = true; return 0; }
        case WM_KEYDOWN: case WM_SYSKEYDOWN: { bool c = GetKeyState(VK_CONTROL) < 0, s = GetKeyState(VK_SHIFT) < 0, a = GetKeyState(VK_MENU) < 0, win = GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0; int ch = (w >= '0' && w <= '9') || (w >= 'A' && w <= 'Z') || w == ' ' ? (int)w : 0; in.keys.push_back({vk(w), c, s, ch, (c ? 1 : 0) | (a ? 2 : 0) | (s ? 4 : 0) | (win ? 8 : 0)}); S->dirty = true; if (m == WM_SYSKEYDOWN && !ch) break; return 0; }
        case WM_DROPFILES: { auto d = (HDROP)w; UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0); for (UINT i = 0; i < n && i < 100; i++) { wchar_t b[2048]; if (DragQueryFileW(d, i, b, 2048)) S->win->dropFile(N(b)); } DragFinish(d); return 0; }
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { auto c = S->win->cursorHint(); SetCursor(c == "none" ? nullptr : LoadCursorW(nullptr, c == "link" ? IDC_HAND : c == "text" ? IDC_IBEAM : IDC_ARROW)); return TRUE; } break; case WM_SHOW: showMain(); return 0;
    } return DefWindowProcW(h, m, w, l);
}
void paintMain(float dt) {
    RECT r; GetClientRect(g_main, &r); int w = r.right, h = r.bottom; if (w < 10 || h < 10) return; if (S->surf.width() != w || S->surf.height() != h) { S->surf.reset(w, h); S->dirty = true; } S->win->inputChanged = S->dirty; auto hint = S->win->cursorHint(); LARGE_INTEGER a, b, f; QueryPerformanceCounter(&a); S->win->frame(S->surf, S->dpi, S->in, dt); S->dirty = false; QueryPerformanceCounter(&b); QueryPerformanceFrequency(&f); auto& i = S->in; i.pressed = i.released = i.dbl = i.right = false; i.wheel = 0; i.text.clear(); i.keys.clear(); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; HDC dc = GetDC(g_main); Rect q = S->win->painted; int x0 = std::max(0, (int)(q.x * S->dpi)), y0 = std::max(0, (int)(q.y * S->dpi)), x1 = std::min(w, (int)std::ceil(q.r() * S->dpi)), y1 = std::min(h, (int)std::ceil(q.b() * S->dpi)); if (x1 > x0 && y1 > y0) SetDIBitsToDevice(dc, x0, y0, x1 - x0, y1 - y0, x0, h - y1, 0, h, S->surf.pixels(), &bi, DIB_RGB_COLORS); ReleaseDC(g_main, dc); if (hint != S->win->cursorHint()) { POINT p; GetCursorPos(&p); if (WindowFromPoint(p) == g_main) SendMessageW(g_main, WM_SETCURSOR, (WPARAM)g_main, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE)); } BOOL dark = S->win->theme().dark; DwmSetWindowAttribute(g_main, 20, &dark, sizeof dark);
}
int watchdog(DWORD pid) { HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, pid); if (!p) return 1; SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); WaitForSingleObject(p, INFINITE); CloseHandle(p); if (GetFileAttributesW(g_marker.c_str()) != INVALID_FILE_ATTRIBUTES) restoreCursors(); return 0; }
}  // namespace

// Fast frames are shown at a fixed moment after the screen refreshes, so each one lands in exactly one
// refresh and motion doesn't beat against the display. Only our own wake-up time moves: nothing blocks,
// and without timing from the compositor the plain timer is used. (DwmFlush was tried first and halved
// the frame rate on the CI desktop, because it waits for a whole composition.)
static LONGLONG snapToRefresh(LONGLONG want, LONGLONG now, LONGLONG freq) {
    static LONGLONG vblank = 0, period = 0, asked = -1;
    if (asked < 0 || now - asked > freq) {
        asked = now; period = 0; DWM_TIMING_INFO ti{}; ti.cbSize = sizeof ti;
        if (SUCCEEDED(DwmGetCompositionTimingInfo(nullptr, &ti)) && ti.qpcRefreshPeriod > 0) { vblank = (LONGLONG)ti.qpcVBlank; period = (LONGLONG)ti.qpcRefreshPeriod; }
    }
    if (period < freq / 500 || period > freq / 20) return want;      // no timing, or a rate we don't believe
    LONGLONG off = freq / 1000, d = want - vblank - off + period / 2, n = d >= 0 ? d / period : -((-d + period - 1) / period);
    LONGLONG t = vblank + n * period + off; if (t <= now + period / 4) t += period;
    return t;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc); bool hidden = false, safe = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0; DWORD wd = 0; bool restoreOnly = false; for (int i = 1; i < argc; i++) { std::wstring a = argv[i]; if (a == L"--hidden") hidden = true; if (a == L"--safe") safe = true; if (a == L"--restore") restoreOnly = true; if (a == L"--watchdog" && i + 1 < argc) wd = _wtoi(argv[++i]); } CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (wd || restoreOnly) { WinHost h; if (restoreOnly) { if (HWND o = FindWindowW(L"AceCursorMsg", nullptr)) { DWORD pid; GetWindowThreadProcessId(o, &pid); HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, pid); PostMessageW(o, WM_QUIT, 0, 0); if (p) { WaitForSingleObject(p, 5000); CloseHandle(p); } } restoreCursors(); return 0; } return watchdog(wd); }
    HANDLE mx = CreateMutexW(nullptr, FALSE, L"Local\\AceCursor.single"); if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND o = FindWindowW(CLS, nullptr)) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(o, WM_SHOW, 0, 0); } return 0; }
    static State st; S = &st; st.host.app = &st.app; bool crashed = GetFileAttributesW(g_marker.c_str()) != INVALID_FILE_ATTRIBUTES; if (crashed) restoreCursors(); SetUnhandledExceptionFilter(onCrash); st.app.load(); st.app.safeMode = safe; if (crashed) st.app.say("AceCursor closed unexpectedly last time. Your normal cursor was put back first."); st.win = std::make_unique<MainWindow>(st.app);
    { wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); std::wstring c = L"\"" + std::wstring(p) + L"\" --watchdog " + std::to_wstring(GetCurrentProcessId()); STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi; if (CreateProcessW(nullptr, c.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); } }
    WNDCLASSEXW wc{sizeof wc}; wc.hInstance = inst; wc.lpfnWndProc = msgProc; wc.lpszClassName = L"AceCursorMsg"; RegisterClassExW(&wc); g_msg = CreateWindowExW(WS_EX_TOOLWINDOW, L"AceCursorMsg", L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr); wc.lpfnWndProc = mainProc; wc.lpszClassName = CLS; wc.style = CS_DBLCLKS; wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); RegisterClassExW(&wc);
    POINT o{0, 0}; st.dpi = dpiAt(o); MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi); int ww = std::min<int>((int)(1200 * st.dpi), mi.rcWork.right - mi.rcWork.left - 20), wh = std::min<int>((int)(800 * st.dpi), mi.rcWork.bottom - mi.rcWork.top - 20); g_main = CreateWindowExW(WS_EX_ACCEPTFILES, CLS, L"AceCursor", WS_OVERLAPPEDWINDOW, (mi.rcWork.left + mi.rcWork.right - ww) / 2, (mi.rcWork.top + mi.rcWork.bottom - wh) / 2, ww, wh, nullptr, nullptr, inst, nullptr); st.pet.create(inst); st.fx.create(inst);
    RAWINPUTDEVICE rd{1, 2, RIDEV_INPUTSINK, g_msg}; RegisterRawInputDevices(&rd, 1, sizeof rd); st.taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated"); tray(NIM_ADD); st.host.hotkeysChanged(); WTSRegisterSessionNotification(g_msg, NOTIFY_FOR_THIS_SESSION); HWINEVENTHOOK hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, onForeground, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    POINT c; GetCursorPos(&c); st.app.tick(0, {{(float)c.x, (float)c.y}}, dpiAt(c)); st.app.refresh(); if (!hidden && !st.app.s.startHidden) showMain();
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /*high resolution*/, TIMER_ALL_ACCESS); if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr); LARGE_INTEGER f, last, next; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&last); next = last; double mt = 0; ULONGLONG cpu0 = 0; int frames = 0; double drawMs = 0; float od = dpiAt(c); int still = 0; V2 lp{}; bool drew = false; const wchar_t* bench = _wgetenv(L"ACECURSOR_BENCH"); int moves = 0; std::string seen; double benchT = 0, uiWait = 0; LARGE_INTEGER woke{}; LONGLONG busy = 0; float uiDt = 0;
    while (!st.quit) {
        LARGE_INTEGER now; QueryPerformanceCounter(&now); if (woke.QuadPart) busy += now.QuadPart - woke.QuadPart; double wait = (next.QuadPart - now.QuadPart) / (double)f.QuadPart; if (wait > 0) { LARGE_INTEGER due; due.QuadPart = -(LONGLONG)(wait * 1e7); SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE); MsgWaitForMultipleObjects(1, &timer, FALSE, INFINITE, QS_ALLINPUT & ~QS_RAWINPUT); } QueryPerformanceCounter(&woke); drainRaw(); MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) st.quit = true; TranslateMessage(&m); DispatchMessageW(&m); } QueryPerformanceCounter(&now); if (now.QuadPart < next.QuadPart && !st.quit) { if (!(st.dirty && IsWindowVisible(g_main) && (now.QuadPart - last.QuadPart) > f.QuadPart / 70)) continue; } float dt = (float)((now.QuadPart - last.QuadPart) / (double)f.QuadPart); last = now; if (st.quit) break;
        GetCursorPos(&c); if (bench && (st.ptr.pos.x != c.x || st.ptr.pos.y != c.y)) { moves++; seen = std::to_string((int)st.ptr.pos.x) + "," + std::to_string((int)st.ptr.pos.y) + ">" + std::to_string(c.x) + "," + std::to_string(c.y); } st.ptr.pos = {(float)c.x, (float)c.y}; if (len(st.ptr.pos - lp) > .5f || st.ptr.left || st.ptr.leftDown || st.ptr.rightDown || st.ptr.wheel != 0) { still = 0; lp = st.ptr.pos; } else still++; if (still < 3) od = dpiAt(c); st.checkIn -= dt; if (st.checkIn <= 0) { checkForeground(); st.checkIn = 1; } bool redraw = st.app.tick(dt, st.ptr, od); st.ptr.leftDown = st.ptr.rightDown = st.ptr.middleDown = st.ptr.doubleClick = 0; st.ptr.wheel = 0; LARGE_INTEGER d0, d1; QueryPerformanceCounter(&d0); if (redraw || drew) { auto pb = st.app.petBox(), fb = st.app.fxBox(); if (st.app.live() && !st.app.paused || !pb.visible) st.pet.show(pb, [&](plutovg_canvas_t* cv) { st.app.drawPet(cv, pb); }); st.fx.show(fb, [&](plutovg_canvas_t* cv) { st.app.drawFx(cv, fb); }); } drew = redraw; QueryPerformanceCounter(&d1); drawMs += (d1.QuadPart - d0.QuadPart) * 1000.0 / f.QuadPart; frames++; bool vis = IsWindowVisible(g_main) && !IsIconic(g_main); uiWait -= dt; uiDt += dt; if (vis && (st.dirty || (st.win->nextFps() && uiWait <= .002))) { paintMain(uiDt); uiDt = 0; uiWait = st.win->nextFps() ? 1.0 / st.win->nextFps() : 0; } if (st.app.toastAge < dt * 1.5f) st.dirty = true;
        mt += dt; if (mt >= 1) { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); auto q = [](FILETIME t) { return (ULONGLONG)t.dwHighDateTime << 32 | t.dwLowDateTime; }; ULONGLONG t = q(k) + q(u); SYSTEM_INFO si; GetSystemInfo(&si); float ticks = cpu0 ? (float)((t - cpu0) / 1e5 / mt / si.dwNumberOfProcessors) : 0; cpu0 = t;
            // The system's counter is sampled on the clock tick and misses short bursts timed to the screen, so the time
            // this loop spent awake is measured too and the larger of the two is shown.
            float awake = (float)(busy * 100.0 / f.QuadPart / mt / si.dwNumberOfProcessors); busy = 0; st.app.metrics.cpu = std::max(ticks, awake); PROCESS_MEMORY_COUNTERS_EX pm{}; pm.cb = sizeof pm; if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pm, sizeof pm)) st.app.metrics.memMb = (pm.PrivateUsage ? pm.PrivateUsage : pm.PagefileUsage ? pm.PagefileUsage : pm.WorkingSetSize) / 1048576.f; st.app.metrics.fps = (int)std::lround(frames / mt); st.app.metrics.frameMs = frames ? (float)(drawMs / frames) : 0; if (bench) { printf("bench t=%.0f act=%s cpu=%.2f%% ticks=%.2f%% awake=%.2f%% mem=%.1fMB ws=%.1f fps=%d draw=%.3fms applied=%d ptr=%.0f,%.0f pet=%.0f,%.0f still=%.1f moves=%d %s\n", benchT += mt, actName(st.app.pet.act()), st.app.metrics.cpu, ticks, awake, st.app.metrics.memMb, pm.WorkingSetSize / 1048576.0, st.app.metrics.fps, st.app.metrics.frameMs, st.app.lastApplied, st.ptr.pos.x, st.ptr.pos.y, st.app.pet.pos().x, st.app.pet.pos().y, st.app.pet.still(), moves, seen.c_str()); moves = 0; fflush(stdout); } frames = 0; drawMs = 0; mt = 0; if (vis && st.win->page == Page::Settings) st.dirty = true; }
        double fps = st.app.live() && !st.app.paused ? st.app.wantedFps() : 2; if (vis) fps = std::max(fps, st.dirty ? 60.0 : (double)st.win->nextFps()); next.QuadPart = now.QuadPart + (LONGLONG)(f.QuadPart / fps); if (fps >= 50) next.QuadPart = snapToRefresh(next.QuadPart, now.QuadPart, f.QuadPart); static float lastE = 0; float en = st.app.s.enabled + st.app.paused * 2 + st.app.suspended * 4.f; if (en != lastE) { lastE = en; tray(NIM_MODIFY); }
    }
    if (hook) UnhookWinEvent(hook); tray(NIM_DELETE); restoreCursors(); st.app.save(); CloseHandle(mx); ExitProcess(0);
}
