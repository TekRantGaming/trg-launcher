// RecompLauncher's two windowless modes (ProjectConfig::recomplauncher; RecompLauncher's docs/DEVELOPERS.md).
//
// RecompLauncher installs and updates the release, asks the player for their files on its own setup screen and
// starts the game from its own library, so this launcher's window is skipped:
//
//   --prepare --game=<package> [--update=<package>] [--dlc=<package> ...]
//       Its setup step ("prepare" in recomplauncher.json). Installs the game from the player's package, the title
//       update and each DLC pack given (a pack installed before and not given now is taken out again), then builds
//       the shaders (GameInfo::prepares_shaders), printing "progress <0..1> <text>" lines as it goes. A file that is
//       wrong is reported as "wrong-input <id> <reason>". Already set up for this version with the same files:
//       "progress 1 Already built". Exits 0 when the game is ready to play.
//       A collection whose games come from several discs names each program folder's files: --game.<folder>=,
//       --update.<folder>=, --dlc.<folder>= (a folder given nothing and not set up before is left as it is).
//   --play [--game-id=<id>] [game arguments]
//       Starts the game (the first unless --game-id names one) at once with the arguments Play gives it (and the player's own after them), waits
//       for it and returns its exit code, so RecompLauncher sees how the game ended.
//
// Everything goes in RECOMPLAUNCHER_DATA (games.cpp, LauncherDir), and nothing updates itself (app.cpp).

#include "recomp_launcher.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

#include <trg/settings.h>

#include "addons.h"
#include "game_settings.h"
#include "games.h"
#include "install.h"
#include "shaders.h"

namespace fs = std::filesystem;

namespace trg::hub {
namespace {

double Now() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// One "progress" line, only when something changed (or every 10 seconds, so RecompLauncher sees it is alive).
void Progress(double fraction, const std::string& text) {
  static std::string last_line;
  static double last_time = -100;
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.3f", fraction < 0 ? 0.0 : (fraction > 1 ? 1.0 : fraction));
  const std::string line = std::string("progress ") + buf + " " + text;
  if (line == last_line && Now() - last_time < 10.0) return;
  last_line = line;
  last_time = Now();
  std::printf("%s\n", line.c_str());
  std::fflush(stdout);
}

int WrongInput(const char* id, const std::string& reason) {
  std::printf("wrong-input %s %s\n", id, reason.c_str());
  std::printf("%s\n", reason.c_str());
  std::fflush(stdout);
  return 1;
}

// Runs a job until it ends, showing its progress between `from` and `to`. "" on success.
std::string RunJob(GameJobs& jobs, double from, double to) {
  double last = -1;
  while (jobs.task.running()) {
    const double f = jobs.task.fraction();
    if (Now() - last > 1.0) {
      Progress(from + (to - from) * (f < 0 ? 0 : f), jobs.task.label());
      last = Now();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  std::string error;
  jobs.task.Finish(&error);
  return error;
}

std::string Value(const std::string& arg, const char* name) {
  const std::string prefix = std::string("--") + name + "=";
  return arg.rfind(prefix, 0) == 0 ? arg.substr(prefix.size()) : std::string();
}

// The stamp of what this version set up: the port's version, the title update and the DLC files given.
std::string SetupStamp(const std::string& game, const std::string& update, const std::vector<std::string>& dlc) {
  std::string s = Project().version + "|" + game + "|" + update;
  for (const std::string& d : dlc) s += "|" + d;
  return s;
}

}  // namespace

// Builds the shaders when they are not ready for this version and title update, or their store is damaged
// (GameInfo::verifies_shaders). 0 when they are ready, 2 when they could not be built.
int PrepareShadersIfNeeded(TextFileSettings& launcher, const GameInfo& game, double from, double to) {
  if (!game.prepares_shaders || ShadersReady(launcher, game)) return 0;
  ShaderJob job;
  std::string error;
  Progress(from, "Preparing the shaders for your graphics card");
  if (!job.Start(game, {}, &error)) {
    std::printf("%s\n", error.c_str());
    return 2;
  }
  double last = -1;
  while (job.running()) {
    job.Poll(Now());
    const ShaderProgress& p = job.progress();
    if (Now() - last > 2.0) {
      const double f = p.total > 0 ? double(p.done) / double(p.total) : 0.0;
      Progress(from + (to - from) * f, p.stage.empty() ? std::string("Preparing the shaders") : p.stage);
      last = Now();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
  if (job.state() != ShaderJob::State::kDone) {
    const std::string why = !job.error().empty() ? job.error() : job.progress().message;
    std::printf("The shaders could not be prepared%s%s\n", why.empty() ? "." : ": ", why.c_str());
    return 2;
  }
  MarkShadersReady(launcher, game, job.progress().total);
  return 0;
}

namespace {

// What --prepare was given for one program folder.
struct FolderFiles {
  const GameInfo* game = nullptr;  // the first game of the folder (they share its install, add-ons and shaders)
  std::string game_input = "game", update_input = "update";  // the input names a wrong file is reported under
  std::string game_file, update_file;
  std::vector<std::string> dlc_files;
};

// Sets up one program folder: its game, title update, DLC and shaders, reported between `from` and `to`. 0 when it
// is ready to play.
int PrepareFolder(TextFileSettings& launcher, FolderFiles f, double from, double to) {
  const GameInfo& game = *f.game;
  auto at = [&](double x) { return from + (to - from) * x; };
  const std::string stamp_key = "recomplauncher_setup_" + FolderOf(game);
  // keeps_copy: a run after an update comes without the player's copy (the game is already in), so it counts as
  // the copy that was given last time.
  if (f.game_file.empty()) f.game_file = launcher.Get(stamp_key + "_game");
  const std::string stamp = SetupStamp(f.game_file, f.update_file, f.dlc_files);

  // A setup cut off last time (RecompLauncher ends the whole process tree) is finished or undone first.
  if (const std::string recovered = RecoverAddons(game); !recovered.empty()) std::printf("%s\n", recovered.c_str());

  const bool ready = DetectState(game) == GameState::kInstalled &&
                     (!game.prepares_shaders || ShadersReady(launcher, game));
  if (ready && launcher.Get(stamp_key) == stamp) {
    Progress(at(1), std::string(game.title) + ": already built");
    return 0;
  }
  launcher.Set(stamp_key, "");  // written again only when everything below finished
  launcher.Save();

  GameJobs jobs;
  // 1. The game, from the player's package (kept as it is when the same copy is already in).
  if (!f.game_file.empty() && (!BaseInstalled(game) || launcher.Get(stamp_key + "_game") != f.game_file)) {
    const bool disc = game.source == InstallSource::kDisc;
    Progress(at(0.02), disc ? "Copying the game's files from your disc image" : "Copying the game's files from your package");
    StartInstall(game, f.game_file, jobs);  // a disc image or a package, as the game's InstallSource says
    if (std::string err = RunJob(jobs, at(0.02), at(0.35)); !err.empty()) return WrongInput(f.game_input.c_str(), err);
    launcher.Set(stamp_key + "_game", f.game_file);
    launcher.Save();
  }
  if (!BaseInstalled(game))
    return WrongInput(f.game_input.c_str(), std::string("Choose your ") + game.title +
                                                (game.source == InstallSource::kDisc ? " disc image." : " package."));

  // 2. The title update.
  if (HasTitleUpdateStep(game)) {
    std::string have;
    const bool installed = TitleUpdateInstalled(game, &have);
    const bool right = installed && (!game.title_update.version || have == game.title_update.version);
    if (!f.update_file.empty() && (!right || launcher.Get(stamp_key + "_update") != f.update_file)) {
      Progress(at(0.36), "Adding the title update");
      StartTitleUpdateInstall(game, f.update_file, jobs);
      if (std::string err = RunJob(jobs, at(0.36), at(0.45)); !err.empty())
        return WrongInput(f.update_input.c_str(), err);
      launcher.Set(stamp_key + "_update", f.update_file);
      launcher.Save();
    } else if (!right && game.title_update.required) {
      return WrongInput(f.update_input.c_str(), std::string(game.title) + " needs its " +
                                                    (game.title_update.name ? game.title_update.name : "title update") +
                                                    ".");
    }
  }

  // 3. DLC: each pack given goes in; one installed before and not given now comes out.
  std::set<std::string> wanted;
  for (size_t i = 0; i < f.dlc_files.size(); ++i) {
    const PackageInfo info = ReadPackageInfo(f.dlc_files[i]);
    const DlcInfo* d = info.ok ? MatchDlcPackage(game, f.dlc_files[i], info.display_name) : nullptr;
    const std::string input = "dlc" + std::to_string(i + 1);
    if (!d) return WrongInput(input.c_str(), "That is not one of " + std::string(game.title) + "'s DLC packs.");
    wanted.insert(d->id);
    if (DlcInstalled(game, *d)) continue;
    Progress(at(0.46), std::string("Adding ") + d->name);
    StartDlcInstall(game, f.dlc_files[i], jobs);
    if (std::string err = RunJob(jobs, at(0.46), at(0.55)); !err.empty()) return WrongInput(input.c_str(), err);
  }
  for (const DlcInfo& d : game.dlc) {
    if (wanted.count(d.id) || !DlcInstalled(game, d)) continue;
    Progress(at(0.56), std::string("Taking out ") + d.name);
    StartRemoveDlc(game, d, jobs);
    RunJob(jobs, at(0.56), at(0.6));
  }

  // 4. The shaders, for this version and title update.
  if (const int code = PrepareShadersIfNeeded(launcher, game, at(0.6), at(0.99)); code != 0) return code;

  launcher.Set(stamp_key, stamp);
  launcher.Save();
  return 0;
}

}  // namespace

int RunPrepare(int argc, char** argv) {
  // One entry per program folder, in the order of the games. --game=, --update= and --dlc...= are the first
  // folder's; a collection with several folders names each with --game.<folder>=, --update.<folder>= and
  // --dlc<n>.<folder>= (recomplauncher.json passes one disc input per program).
  std::vector<FolderFiles> folders;
  for (const GameInfo& g : Games()) {
    bool seen = false;
    for (const FolderFiles& f : folders) seen = seen || FolderOf(*f.game) == FolderOf(g);
    if (!seen) folders.push_back({&g});
  }
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    const size_t eq = a.find('=');
    if (a.rfind("--", 0) != 0 || eq == std::string::npos) continue;
    std::string key = a.substr(2, eq - 2), folder;
    const std::string value = a.substr(eq + 1);
    if (const size_t dot = key.find('.'); dot != std::string::npos) {
      folder = key.substr(dot + 1);
      key = key.substr(0, dot);
    }
    FolderFiles* f = nullptr;
    for (FolderFiles& x : folders)
      if (folder.empty() ? &x == &folders.front() : FolderOf(*x.game) == folder) f = &x;
    if (!f || value.empty()) continue;
    if (key == "game") {
      f->game_file = value;
    } else if (key == "update") {
      f->update_file = value;
    } else if (key.rfind("dlc", 0) == 0) {
      f->dlc_files.push_back(value);
    }
  }
  TextFileSettings launcher(LauncherDir() + "/" + Project().id + ".txt");
  // The file recomplauncher.json's prepare.done names: there only while the games given are set up.
  const fs::path done_file = fs::u8path(LauncherDir() + "/" + Project().id + ".prepared");
  std::error_code ec;
  fs::remove(done_file, ec);

  // A folder with no file given and nothing installed yet is left for later (its games stay unset up); with one
  // folder it is an error, as before.
  std::vector<FolderFiles*> todo;
  // The input a wrong file is reported under, as recomplauncher.json names it: one game is "game"; a collection gives
  // each program's copy as disc1, disc2... in the order of the games (the schema's games example), and "update".
  for (size_t i = 0; i < folders.size(); ++i) {
    FolderFiles& f = folders[i];
    f.game_input = folders.size() == 1 ? "game" : "disc" + std::to_string(i + 1);
    const bool known = !f.game_file.empty() || BaseInstalled(*f.game) ||
                       !launcher.Get(("recomplauncher_setup_" + FolderOf(*f.game) + "_game").c_str()).empty();
    if (known || folders.size() == 1) todo.push_back(&f);
  }
  if (todo.empty()) return WrongInput(folders.size() == 1 ? "game" : "disc1", "Choose a game's copy.");
  std::string stamp;
  for (size_t i = 0; i < todo.size(); ++i) {
    const double from = double(i) / double(todo.size()), to = double(i + 1) / double(todo.size());
    if (const int code = PrepareFolder(launcher, *todo[i], from, to); code != 0) return code;
    stamp += FolderOf(*todo[i]->game) + "\n";
  }
  std::FILE* f = nullptr;
#if defined(_WIN32)
  _wfopen_s(&f, done_file.wstring().c_str(), L"wb");
#else
  f = std::fopen(done_file.c_str(), "wb");
#endif
  if (f) {
    std::fprintf(f, "%s", stamp.c_str());
    std::fclose(f);
  }
  Progress(1, "Ready to play");
  return 0;
}

int RunPlay(int argc, char** argv) {
  // --game-id=<id> picks one game of a collection (recomplauncher.json games[].args); the first by default.
  const GameInfo* pick = &Games().front();
  for (int i = 1; i < argc; ++i) {
    const std::string id = Value(argv[i], "game-id");  // before or after --play (games[].args follow start.args)
    for (const GameInfo& g : Games())
      if (!id.empty() && id == g.id) pick = &g;
  }
  const GameInfo& game = *pick;
  if (DetectState(game) != GameState::kInstalled) {
    std::printf("%s is not set up yet. Set it up again in RecompLauncher.\n", game.title);
    return 4;
  }
  // Shaders that are missing or damaged are built again first (the game would otherwise build them as it plays).
  {
    TextFileSettings launcher(LauncherDir() + "/" + Project().id + ".txt");
    if (PrepareShadersIfNeeded(launcher, game, 0.0, 1.0) != 0)
      std::printf("Starting without prepared shaders: they are built as you play.\n");
  }
  std::vector<std::string> args = GameStartArgs(game);
  {
    TextFileSettings launcher(LauncherDir() + "/" + Project().id + ".txt");
    AddPlayArgs(game, launcher, args);
  }
  {
    TomlSettings settings(GameSettingsPath(game));
    if (Project().features.output_resolution) SetOutput(settings, game, 1920, 1080, true);
    settings.Save();
  }
  // The player's own launch options come after --play. A frame rate among them (a recomplauncher.json setting) wins
  // over the tile's own from the launcher's settings.
  bool after = false;
  const std::string frame_rate = "--" + Project().setting_prefix + "frame_rate=";
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (after && Value(a, "game-id").empty()) {
      if (a.rfind(frame_rate, 0) == 0)
        args.erase(std::remove_if(args.begin(), args.end(),
                                  [&](const std::string& x) { return x.rfind(frame_rate, 0) == 0; }),
                   args.end());
      args.push_back(a);
    }
    if (a == "--play") after = true;
  }
  const std::string exe = GameExePath(game), dir = GameDir(game);
  std::error_code ec;
  fs::create_directories(fs::u8path(dir), ec);
#if defined(_WIN32)
  auto wide = [](const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), w.data(), n);
    return w;
  };
  std::wstring cmd = L"\"" + wide(exe) + L"\"";
  for (const std::string& a : args) {  // --name=value: the value in quotes (paths with spaces)
    const size_t eq = a.find('=');
    cmd += eq == std::string::npos ? L" " + wide(a) : L" " + wide(a.substr(0, eq + 1)) + L"\"" + wide(a.substr(eq + 1)) + L"\"";
  }
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  const std::wstring wdir = wide(dir);
  if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, wdir.c_str(), &si, &pi)) {
    std::printf("%s could not be started.\n", game.title);
    return 5;
  }
  CloseHandle(pi.hThread);
  AllowSetForegroundWindow(pi.dwProcessId);
  WaitForSingleObject(pi.hProcess, INFINITE);
  DWORD code = 0;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hProcess);
  return int(code);
#else
  std::vector<std::string> argv_s = {exe};
  argv_s.insert(argv_s.end(), args.begin(), args.end());
  std::vector<char*> cargv;
  for (std::string& a : argv_s) cargv.push_back(a.data());
  cargv.push_back(nullptr);
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addchdir_np(&actions, dir.c_str());
  pid_t pid = 0;
  const int err = posix_spawn(&pid, exe.c_str(), &actions, nullptr, cargv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  if (err != 0) {
    std::printf("%s could not be started.\n", game.title);
    return 5;
  }
  int status = 0;
  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

}  // namespace trg::hub
