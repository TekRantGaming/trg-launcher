#include "games.h"

#include "addons.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>

#include <trg/settings.h>
#include <trg/updater.h>

#include <SDL.h>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#endif

namespace trg::hub {
namespace fs = std::filesystem;

namespace {

std::string Utf8(const fs::path& p) {
  auto s = p.generic_u8string();
  return std::string(s.begin(), s.end());
}

fs::path PathOf(const std::string& utf8) { return fs::u8path(utf8); }

}  // namespace

const std::vector<GameInfo>& Games() { return Project().games; }
int GameCount() { return int(Project().games.size()); }

std::string ProgramDir() {
  static const std::string dir = [] {
#if defined(_WIN32)
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, buf, DWORD(std::size(buf)));
    if (n > 0 && n < std::size(buf)) return Utf8(fs::path(buf).parent_path());
#else
    std::error_code ec;
    const fs::path exe = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) return Utf8(exe.parent_path());
#endif
    return Utf8(fs::current_path());
  }();
  return dir;
}

namespace {
std::string EnvPath(const char* name) {
  const char* v = std::getenv(name);
  if (!v || !*v) return "";
  std::string s = v;
  for (char& c : s)
    if (c == '\\') c = '/';
  while (s.size() > 1 && s.back() == '/') s.pop_back();
  return s;
}
#if !defined(_WIN32)
// XDG_DATA_HOME, or ~/.local/share: where the SDK keeps each game's user folder too.
std::string DataHome() {
  if (const char* x = getenv("XDG_DATA_HOME"); x && *x) return x;
  return std::string(getenv("HOME") ? getenv("HOME") : ".") + "/.local/share";
}
#endif
}  // namespace

bool UnderRecompLauncher() {
  const char* v = std::getenv("RECOMPLAUNCHER");
  return Project().recomplauncher && v && std::string(v) == "1";
}

std::string LauncherDir() {
  static const std::string dir = [] {
    // RecompLauncher's {data} folder: the one place it moves, backs up and keeps through updates.
    if (UnderRecompLauncher())
      if (std::string data = EnvPath("RECOMPLAUNCHER_DATA"); !data.empty()) return data;
#if defined(_WIN32)
    return ProgramDir();
#else
    // On Linux the launcher and the games are inside the read only AppImage. Portable: a folder beside the
    // AppImage (or beside an unpacked AppDir); otherwise the user's data folder.
    if (Project().portable) {
      if (std::string appimage = EnvPath("APPIMAGE"); !appimage.empty())
        return fs::u8path(appimage).parent_path().generic_u8string() + "/" + Project().linux_data_folder;
      if (std::string appdir = EnvPath("APPDIR"); !appdir.empty()) return appdir + "/" + Project().linux_data_folder;
      return ProgramDir() + "/" + Project().linux_data_folder;
    }
    return DataHome() + "/" + Project().linux_data_folder;
#endif
  }();
  return dir;
}

// Features::output_resolution: how a game shows a picture `height` pixels high (16:9). Its own video mode when it
// draws at that height by itself (GameInfo::native_heights), otherwise a native height times the draw scale: an exact
// match if there is one (the larger native height first), else the smallest size above, so the picture is drawn at
// least as large as it is shown.
namespace {

struct OutputSize {
  int mode_height = 720;
  int scale = 1;
};
OutputSize OutputFor(const GameInfo& game, int height) {
  std::vector<int> natives;
  for (const char* c = game.native_heights ? game.native_heights : "720"; *c;) {
    natives.push_back(std::atoi(c));
    while (*c && *c != ',') ++c;
    if (*c) ++c;
  }
  std::sort(natives.rbegin(), natives.rend());
  OutputSize best{natives.back(), 1};
  int best_h = 0;
  for (int m : natives)
    for (int scale = 1; scale <= 8; ++scale) {
      const int h = m * scale;
      if (h == height) return {m, scale};
      const bool better = best_h < height ? h > best_h : (h >= height && h < best_h);
      if (better) best = {m, scale}, best_h = h;
    }
  return best;
}

}  // namespace

void SetOutput(trg::SettingsStore& st, const GameInfo& game, int width, int height, bool only_if_missing) {
  if (only_if_missing) {
    if (!st.Get("video_mode_height").empty()) return;
    if (!st.Get("window_height").empty()) {  // a window size chosen before this row existed is kept
      width = st.GetInt("window_width", 0);
      height = st.GetInt("window_height", 0);
    }
  }
  int out_h = height;
  if (out_h == 0) {
    SDL_DisplayMode dm{};
    out_h = SDL_GetDesktopDisplayMode(0, &dm) == 0 ? dm.h : 1080;
  }
  const OutputSize o = OutputFor(game, out_h);
  st.SetInt("window_width", width);
  st.SetInt("window_height", height);
  st.SetInt("video_mode_width", o.mode_height * 16 / 9);
  st.SetInt("video_mode_height", o.mode_height);
  st.SetInt("resolution_scale", o.scale);
  st.Save();
}

std::string FolderOf(const GameInfo& game) { return game.folder ? game.folder : game.id; }

std::string FrameRateKey(const GameInfo& game) { return std::string(game.id) + ".frame_rate"; }

std::string GameDir(const GameInfo& game) { return LauncherDir() + "/games/" + FolderOf(game); }
std::string GameDataDir(const GameInfo& game) { return GameDir(game) + "/game"; }

std::vector<std::string> GameStartArgs(const GameInfo& game) {
  std::vector<std::string> args = {"--game_data_root=" + GameDataDir(game)};
  // Back and Start, or holding Esc, closes the game (game_side/return_to_launcher.cpp).
  if (!Project().from_launcher_flag.empty()) args.push_back(Project().from_launcher_flag);
  // Portable: the game's config file, saves, logs and caches go in its folder (ReXGlue v0.12's app.root).
  if (Project().portable) args.push_back("--app.root=" + GameDir(game));
  return args;
}

void AddPlayArgs(const GameInfo& game, trg::SettingsStore& launcher, std::vector<std::string>& args) {
  // A game sharing its program keeps its own frame rate in the launcher's settings (settings_screen.cpp).
  if (game.folder && Project().features.frame_rate)
    args.push_back("--" + Project().setting_prefix + "frame_rate=" + launcher.Get(FrameRateKey(game).c_str(), "60"));
  if (game.launch_args) {  // the game's own arguments (GameInfo::launch_args), split at spaces
    std::string word;
    for (const char* c = game.launch_args;; ++c) {
      if (*c && *c != ' ') {
        word += *c;
        continue;
      }
      if (!word.empty()) args.push_back(word);
      word.clear();
      if (!*c) break;
    }
  }
}

#if defined(_WIN32)
std::string GameProgramDir(const GameInfo& game) { return ProgramDir() + "/games/" + FolderOf(game); }
std::string GameExePath(const GameInfo& game) { return GameProgramDir(game) + "/" + game.exe; }
std::string GameSettingsPath(const GameInfo& game) { return GameDir(game) + "/" + FolderOf(game) + ".toml"; }
#else
std::string GameProgramDir(const GameInfo&) { return ProgramDir(); }
// The games come inside the AppImage, beside the launcher, without ".exe"; each reads its settings from its user
// folder (the games' OnConfigurePaths).
std::string GameExePath(const GameInfo& game) {
  std::string exe = game.exe;
  if (exe.size() > 4 && exe.compare(exe.size() - 4, 4, ".exe") == 0) exe.resize(exe.size() - 4);
  return ProgramDir() + "/" + exe;
}
std::string GameSettingsPath(const GameInfo& game) {
  if (Project().portable) return GameDir(game) + "/" + FolderOf(game) + ".toml";  // the game's app.root
  return SavesDir(game) + "/" + FolderOf(game) + ".toml";
}
#endif
std::string BackupsDir(const GameInfo& game) { return LauncherDir() + "/save-backups/" + FolderOf(game); }
std::string CacheDir() { return LauncherDir() + "/cache"; }

std::string SavesDir(const GameInfo& game) {
  if (Project().portable) return GameDir(game) + "/user";  // ReXGlue v0.12: {app.root}/user
#if defined(_WIN32)
  PWSTR docs = nullptr;
  std::string out;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &docs))) {
    out = Utf8(fs::path(docs) / FolderOf(game));
  }
  CoTaskMemFree(docs);
  return out;
#else
  return DataHome() + "/" + FolderOf(game);  // the SDK's user folder for the game
#endif
}

GameState DetectState(const GameInfo& game) {
  std::error_code ec;
  if (!fs::exists(PathOf(GameExePath(game)), ec)) return GameState::kNotDownloaded;
  if (!fs::exists(PathOf(GameDataDir(game) + "/default.xex"), ec)) return GameState::kDownloaded;
  if (RequiredAddonsMissing(game)) return GameState::kDownloaded;  // setup goes on: the title update (addons.h)
  return GameState::kInstalled;
}

bool BaseInstalled(const GameInfo& game) {
  std::error_code ec;
  return fs::exists(PathOf(GameDataDir(game) + "/default.xex"), ec);
}

std::string InstalledVersion(const GameInfo& game) {
#if defined(_WIN32)
  auto manifest = trg::update::ReadManifest(GameProgramDir(game) + "/update-files.txt");
  return manifest ? manifest->version : std::string();
#else
  (void)game;
  return Project().version;  // the games come inside the launcher's AppImage and update with it
#endif
}

}  // namespace trg::hub
