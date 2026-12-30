#pragma once
#include "core/app.h"
#include <filesystem>
struct FakeHost : ace::Host {
    int applied = 0, restored = 0, wavs = 0; std::string dir = (std::filesystem::temp_directory_path() / "acecursor-test").string(), open, save_; bool dark = true; std::vector<ace::RoleFile> last;
    bool systemCursorsSupported() const override { return true; } std::string systemCursorNote() const override { return ""; } int applySystemCursors(const std::vector<ace::RoleFile>& r) override { applied++; last = r; return (int)r.size(); } void restoreSystemCursors() override { restored++; } void playWav(const ace::Bytes&) override { wavs++; }
    std::string openFile(const std::vector<ace::FileFilter>&) override { return open; } std::vector<std::string> openFiles(const std::vector<ace::FileFilter>&) override { return open.empty() ? std::vector<std::string>{} : std::vector<std::string>{open}; } std::string saveFile(const std::string&, const std::vector<ace::FileFilter>&) override { return save_; } std::vector<std::string> runningApps() override { return {"chrome.exe", "code.exe", "photoshop.exe", "spotify.exe"}; } bool setAutostart(bool) override { return true; } bool systemDark() const override { return dark; } std::string dataDir() const override { return dir; }
};
