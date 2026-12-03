#include "app.h"

#include "addons.h"

#include "discord_icon.inc"
#include "steam_icon.inc"
#include "sounds.h"

#include <filesystem>
#include <fstream>
#include <iterator>

#if defined(_WIN32)
#include <windows.h>
#else
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace trg::hub {
namespace fs = std::filesystem;

namespace {

std::wstring Wide(const std::string& utf8) { return fs::u8path(utf8).make_preferred().wstring(); }

}  // namespace

App::App(AppOptions options, UploadFn upload, SDL_Window* window)
    : options_(std::move(options)), upload_(upload), window_(window) {}

App::~App() { Stop(); }

void App::Start() {
  std::error_code ec;
  fs::create_directories(fs::u8path(LauncherDir() + "/games"), ec);
  launcher_settings_ = std::make_unique<trg::TextFileSettings>(LauncherDir() + "/" + Project().id + ".txt");

#if defined(_WIN32)
  fonts_ = trg::LoadSystemFonts(18.0f);
#else
  // Linux: Noto Sans, from the AppImage (usr/share/fonts beside usr/bin) or the system; the TRG launcher's DejaVu
  // Sans when neither has it.
  {
    auto load = [](const char* name) -> ImFont* {
      for (const std::string dir : {ProgramDir() + "/../share/fonts/", std::string("/usr/share/fonts/google-noto/"),
                                    std::string("/usr/share/fonts/truetype/noto/")}) {
        std::error_code e;
        if (fs::exists(fs::u8path(dir + name), e)) return ImGui::GetIO().Fonts->AddFontFromFileTTF((dir + name).c_str(), 18.0f);
      }
      return nullptr;
    };
    if (ImFont* regular = load("NotoSans-Regular.ttf")) {
      fonts_.size = 18.0f;
      fonts_.regular = regular;
      fonts_.semibold = load("NotoSans-SemiBold.ttf");
      fonts_.bold = load("NotoSans-Bold.ttf");
      if (!fonts_.bold) fonts_.bold = regular;
      if (!fonts_.semibold) fonts_.semibold = fonts_.bold;
      ImGui::GetIO().FontDefault = regular;
    } else {
      fonts_ = trg::LoadSystemFonts(18.0f);
    }
  }
#endif
  sound::SetEnabled(launcher_settings_->GetBool("ui_sounds", true));

  self_updater_.stable_repo = Project().repo;
#if defined(_WIN32)
  self_updater_.asset = Project().launcher_zip + "-*-windows-x64.zip";  // the launcher's own zip in the packages release
#else
  // The AppImage (the launcher and the games together) is replaced as one file.
  self_updater_.asset = Project().launcher_zip + "-*-linux-x86_64.AppImage";
#endif
  self_updater_.tag_prefix = Project().packages_tag_prefix;
  self_updater_.current_version = Project().version;
  self_updater_.program_dir = ProgramDir();
#if defined(_WIN32)
  self_updater_.program_name = Project().launcher_exe + ".exe";
#else
  self_updater_.program_name = Project().launcher_exe;
#endif
  self_updater_.protected_paths = {"games", "save-backups", "cache", Project().id + ".txt"};
  self_updater_.state_file = LauncherDir() + "/update-state.txt";
  if (!g_release_server.empty()) self_updater_.api_base = g_release_server;
  trg::CleanUpAfterUpdate(self_updater_);

  std::vector<int> ids;
  for (const GameInfo& g : Games()) ids.push_back(g.steamgriddb_id);
  art_ = std::make_unique<ArtCache>(ids, upload_);
  {
    std::string png;
    if (Project().logo_png && Project().logo_png_size) {
      png.assign(reinterpret_cast<const char*>(Project().logo_png), Project().logo_png_size);
    } else if (!Project().logo_file.empty()) {
      std::ifstream in(fs::u8path(ProgramDir() + "/" + Project().logo_file), std::ios::binary);
      png.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    int w = 0, h = 0;
    std::vector<unsigned char> rgba;
    if (!png.empty() && DecodeImage(png, w, h, rgba)) logo_ = upload_(w, h, rgba.data());
  }
  {  // the brand marks, white with their alpha, tinted when drawn
    auto mark = [this](const unsigned char* mask, int size) {
      std::vector<unsigned char> rgba(size_t(size) * size * 4, 255);
      for (int i = 0; i < size * size; ++i) rgba[size_t(i) * 4 + 3] = mask[i];
      return upload_(size, size, rgba.data());
    };
    discord_icon_ = mark(kDiscordIcon, kDiscordIconSize);
    steam_icon_ = mark(kSteamIcon, kSteamIconSize);
  }
  StartSteamCheck();
  projects_ = std::make_unique<Projects>(upload_, !options_.offline);
  projects_->Start();

  states_.assign(size_t(GameCount()), GameState::kNotDownloaded);
  games_.resize(size_t(GameCount()));
  for (int i = 0; i < GameCount(); ++i) {
    games_[i] = std::make_unique<GameUi>();
    games_[i]->index = i;
    games_[i]->settings = std::make_unique<TomlSettings>(GameSettingsPath(Games()[i]));
    // A title update or DLC change cut short last time is finished or undone before anything reads the game.
    const std::string recovered = RecoverAddons(Games()[i]);
    if (!recovered.empty()) SetToast(recovered);
  }
  RefreshStates();

  // RecompLauncher installs and updates the game and this launcher itself: nothing here may update itself.
  if (!options_.offline && !UnderRecompLauncher()) {
    art_->Start();
    // Updates install by themselves ("update them automatically when a new
    // version has been released"); the launcher checks once at startup.
#if defined(_WIN32)  // on Linux the games come inside the launcher's AppImage and update with it
    if (launcher_settings_->GetBool("auto_update", true)) {
      for (int i = 0; i < GameCount(); ++i) {
        if (states_[i] != GameState::kNotDownloaded) StartDownload(Games()[i], games_[i]->jobs, true);
      }
    }
#endif
    if (launcher_settings_->GetBool("update_check", true)) trg::StartUpdateCheck(self_updates_, self_updater_, "stable");
  } else if (!options_.offline) {
    art_->Start();  // RecompLauncher: the art still downloads
  } else {
    g_art_downloads_allowed = false;
    art_->Start();  // still loads what is cached; downloads are skipped while offline
  }

  if (options_.hover >= 0 && options_.hover < GameCount()) FocusGameOnHome(options_.hover);
  if (options_.test_play >= 0 && options_.test_play < GameCount()) LaunchGame(options_.test_play);
  if (options_.test_download >= 0 && options_.test_download < GameCount())
    StartDownload(Games()[options_.test_download], games_[options_.test_download]->jobs);
  if (options_.test_install >= 0 && options_.test_install < GameCount()) {
    OpenInstall(options_.test_install);
    StartInstall(Games()[options_.test_install], options_.test_iso, games_[options_.test_install]->jobs);
  }

  // Testing views.
  const std::string& v = options_.view;
  if (v.rfind("hub:", 0) == 0) {
    OpenHub(std::atoi(v.c_str() + 4));
  } else if (v.rfind("game:", 0) == 0) {
    const int g = std::atoi(v.c_str() + 5);
    const size_t colon = v.find(':', 5);
    OpenGameSettings(g, colon == std::string::npos ? nullptr : v.c_str() + colon + 1);
    if (colon != std::string::npos) games_[g]->settings_view.in_rows = true;
  } else if (v.rfind("install:", 0) == 0) {
    OpenInstall(std::atoi(v.c_str() + 8));
  } else if (v == "projects") {
    OpenProjects();
  } else if (v == "settings") {
    OpenCollection();
  } else if (v.rfind("setup:", 0) == 0) {
    const int g = std::atoi(v.c_str() + 6);
    PickFor focus = PickFor::kGame;
    if (v.find(":tu") != std::string::npos) focus = PickFor::kTitleUpdate;
    if (v.find(":dlc") != std::string::npos) focus = PickFor::kDlc;
    OpenSetup(g, focus);
  } else if (v.rfind("shaders:", 0) == 0) {
    OpenShaders(std::atoi(v.c_str() + 8), true);
  } else if (single()) {
    OpenHome();
  }
}

void App::Stop() {
  shader_job_.Stop();
  for (auto& g : games_) {
    if (g) g->jobs.task.Cancel();
  }
  games_.clear();
  projects_.reset();
  art_.reset();
#if defined(_WIN32)
  if (process_) CloseHandle(static_cast<HANDLE>(process_));
#endif
  process_ = nullptr;
}

void App::RefreshStates() {
  for (int i = 0; i < GameCount(); ++i) {
    const GameState was = states_[i];
    states_[i] = DetectState(Games()[i]);
    if (games_[i] && was != states_[i]) games_[i]->achievements.loaded = false;
  }
}

ImVec4 App::clear_color() const { return ImVec4(0.0f, 0.0f, 0.0f, 1.0f); }

void App::OpenHome(int focus_game) {
  RefreshStates();
  if (single()) {
    current_ = 0;
    if (view_ != View::kSingleHome) FocusSingleHomePlay();
    view_ = View::kSingleHome;
    return;
  }
  if (focus_game >= 0) FocusGameOnHome(focus_game);
  if (focus_game == -2) FocusProjectsOnHome();
  view_ = View::kHome;
}

void App::OpenHub(int game) {
  if (single()) {  // the game's page is Home
    OpenHome();
    return;
  }
  if (game < 0 || game >= GameCount()) return;
  current_ = game;
  RefreshStates();
  FocusHubPlay();
  view_ = View::kHub;
}

void App::OpenGameSettings(int game, const char* section) {
  if (game < 0 || game >= GameCount()) return;
  current_ = game;
  GameUi& gu = *games_[game];
  gu.settings->Load();
  gu.achievements.loaded = false;  // read again: the game may have unlocked some since
  gu.settings_view.in_rows = false;
  if (section) {
    const int s = FindGameSection(*this, game, section);
    if (s >= 0) {
      gu.settings_view.section = s;
      gu.settings_view.in_rows = true;
    }
  }
  view_ = View::kSettings;
}

void App::OpenInstall(int game) {
  if (game < 0 || game >= GameCount()) return;
  // The setup screen does the install itself in the single game layout, and for games with add-ons.
  if (single() || HasAddonSteps(Games()[game])) {
    OpenSetup(game, PickFor::kGame);
    return;
  }
  current_ = game;
  view_ = View::kInstall;
}

void App::OpenSetup(int game, PickFor focus) {
  if (game < 0 || game >= GameCount()) return;
  current_ = game;
  RefreshStates();
  FocusSetup(*this, game, focus);
  view_ = View::kSetup;
}

void App::OpenShaders(int game, bool start) {
  if (game < 0 || game >= GameCount()) return;
  current_ = game;
  if (start && !shader_job_.running()) StartShaders(game);
  view_ = View::kShaders;
}

void App::StartShaders(int game) {
  std::vector<std::string> extra;
  if (options_.test_play >= 0) extra.push_back("--user_data_root=" + LauncherDir() + "/test-userdata");
  std::string error;
  if (!shader_job_.Start(Games()[game], extra, &error)) SetToast(error, true);
}

bool App::ShadersWanted(int game) const {
  const GameInfo& g = Games()[game];
  if (!g.prepares_shaders || shaders_skipped_ == game) return false;
  if (!launcher_settings_->GetBool("shaders_before_play", true)) return false;
  return !ShadersReady(*launcher_settings_, g);
}

void App::OpenProjects() { view_ = View::kProjects; }

void App::OpenCollection() {
  if (single()) {  // the launcher's own options are a section of the game's settings
    OpenGameSettings(0, "Launcher");
    return;
  }
  collection_view_.in_rows = false;
  view_ = View::kCollection;
}

const char* App::PrimaryLabel(int game) const {
  if (games_[game]->jobs.task.running()) return "Please wait";
  if (running_game_ == game) return "Playing";
  if (shader_job_.running() && shader_job_.game() == game) return "Preparing";
  switch (states_[game]) {
    case GameState::kNotDownloaded: return "Download";
    case GameState::kDownloaded:  // asks for the player's copy first (the games come in the zip)
      if (single() || HasAddonSteps(Games()[game]))
        return BaseInstalled(Games()[game]) ? "Continue setup" : "Set up";
      return "Play";
    case GameState::kInstalled: return "Play";
  }
  return "";
}

void App::PrimaryAction(int game) {
  if (games_[game]->jobs.task.running()) {
    SetToast("Please wait until " + games_[game]->jobs.task.label() + " finishes.");
    return;
  }
  switch (states_[game]) {
    case GameState::kNotDownloaded:
      StartDownload(Games()[game], games_[game]->jobs);
      break;
    case GameState::kDownloaded:
      OpenInstall(game);
      break;
    case GameState::kInstalled:
      if (ShadersWanted(game))
        OpenShaders(game, true);
      else
        Play(game);
      break;
  }
}

void App::Play(int game) {
  if (launcher_settings_->GetBool("return_note_seen", false)) {
    LaunchGame(game);
    return;
  }
  // The first time: how to come back to the launcher while playing.
  dash::Choose("Coming back here",
               "To come back to the launcher while you play, hold Back and Start together on the controller for a "
               "second, or hold Esc on the keyboard.",
               "Play", [this, game] { LaunchGame(game); }, "Game settings", [this, game] { OpenGameSettings(game); },
               "Play, and don't show this again", [this, game] {
                 launcher_settings_->SetBool("return_note_seen", true);
                 launcher_settings_->Save();
                 LaunchGame(game);
               });
}

GameAchievements& App::achievements(int game) {
  GameUi& gu = *games_[game];
  if (!gu.achievements.loaded && states_[game] == GameState::kInstalled)
    LoadAchievements(Games()[game], gu.achievements, upload_);
  return gu.achievements;
}

const std::vector<Backup>& App::backups(int game) {
  GameUi& gu = *games_[game];
  if (ImGui::GetTime() - gu.backups_read > 3.0) {
    gu.backups = ListBackups(Games()[game]);
    gu.backups_read = ImGui::GetTime();
  }
  return gu.backups;
}

void App::PollManage(int game) {
  GameUi& gu = *games_[game];
  std::string err;
  switch (gu.manage.Finish(&err)) {
    case trg::Task::State::kDone:
      gu.manage_result = "Done.";
      gu.manage_error = false;
      gu.backups_read = -10.0;
      RefreshStates();
      SetToast(gu.manage_result);
      break;
    case trg::Task::State::kFailed:
      gu.manage_result = err;
      gu.manage_error = true;
      SetToast(err, true);
      break;
    default:
      break;
  }
}

bool App::game_running() const { return process_ != nullptr; }

bool App::LaunchGame(int game) {
  if (game_running()) {
    SetToast(running_game_ < GameCount() ? std::string(Games()[running_game_].title) + " is already running."
                                        : std::string("A game is already running."));
    return false;
  }
  if (games_[game]->jobs.task.running()) {
    SetToast("Please wait until the download finishes.");
    return false;
  }
  if (shader_job_.running()) {
    SetToast("Please wait until the shaders are ready, or stop them first.");
    return false;
  }
  const GameInfo& g = Games()[game];
  std::vector<std::string> args = GameStartArgs(g);
  AddPlayArgs(g, *launcher_settings_, args);
  // Testing (--test-play): never the player's own saves in Documents, a private folder instead.
  if (options_.test_play >= 0) args.push_back("--user_data_root=" + LauncherDir() + "/test-userdata");
  // Features::output_resolution: the default size is written before the first Play, so the game gets it too.
  if (Project().features.output_resolution) SetOutput(*games_[game]->settings, g, 1920, 1080, true);
  return Launch(GameExePath(g), GameDir(g), args, g.title, game);
}

bool App::LaunchKingKong() {
  if (game_running()) {
    SetToast("A game is already running.");
    return false;
  }
  return Launch(projects_->king_kong_exe(), projects_->king_kong_dir(), {}, "King Kong Recompiled", kKingKong);
}

bool App::Launch(const std::string& exe, const std::string& dir_utf8, const std::vector<std::string>& args,
                 const std::string& title, int index) {
#if defined(_WIN32)
  std::wstring cmd = L"\"" + Wide(exe) + L"\"";
  for (const std::string& a : args) {  // --name=value: the value in quotes (paths with spaces)
    const size_t eq = a.find('=');
    cmd += eq == std::string::npos ? L" " + Wide(a) : L" " + Wide(a.substr(0, eq + 1)) + L"\"" + Wide(a.substr(eq + 1)) + L"\"";
  }
  std::wstring dir = Wide(dir_utf8);
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi)) {
    SetToast(title + " could not be started.", true);
    return false;
  }
  CloseHandle(pi.hThread);
  AllowSetForegroundWindow(pi.dwProcessId);  // the game brings its window to the front (game_window.cpp)
  sound::Play(sound::Sound::kLaunch);
  process_ = pi.hProcess;
  running_game_ = index;
  // The launcher steps aside while the game runs and comes back when it closes.
  SDL_MinimizeWindow(window_);
  return true;
#else
  // The game starts with the launcher's environment (the AppImage's library path) in its own folder; the launcher
  // stays alive while it runs (Steam and the AppImage mount follow the launcher's process).
  std::error_code ec;
  fs::create_directories(fs::u8path(dir_utf8), ec);
  std::vector<std::string> argv_s = {exe};
  argv_s.insert(argv_s.end(), args.begin(), args.end());
  std::vector<char*> argv;
  for (std::string& a : argv_s) argv.push_back(a.data());
  argv.push_back(nullptr);
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addchdir_np(&actions, dir_utf8.c_str());
  pid_t pid = 0;
  const int err = posix_spawn(&pid, exe.c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  if (err != 0) {
    SetToast(title + " could not be started.", true);
    return false;
  }
  sound::Play(sound::Sound::kLaunch);
  process_ = reinterpret_cast<void*>(intptr_t(pid));
  running_game_ = index;
  SDL_MinimizeWindow(window_);
  return true;
#endif
}

void App::Idle() {
#if defined(_WIN32)
  const bool ended = process_ && WaitForSingleObject(static_cast<HANDLE>(process_), 0) == WAIT_OBJECT_0;
  if (ended) CloseHandle(static_cast<HANDLE>(process_));
#else
  int wstatus = 0;
  const bool ended = process_ && waitpid(pid_t(reinterpret_cast<intptr_t>(process_)), &wstatus, WNOHANG) > 0;
#endif
  if (ended) {
    process_ = nullptr;
    if (running_game_ >= 0 && running_game_ < GameCount()) {
      games_[running_game_]->achievements.loaded = false;  // it may have unlocked some
      games_[running_game_]->backups_read = -10.0;
    }
    running_game_ = -1;
    if (options_.test_play < 0) {
      SDL_RestoreWindow(window_);
      SDL_RaiseWindow(window_);
    } else {
      quit_ = true;  // testing: done when the game closes
    }
    RefreshStates();
  }
  // Downloads and update checks finish here, and installs the player left
  // running; the install screen finishes its own (then goes to the game's page).
  for (int i = 0; i < GameCount(); ++i) {
    GameJobs& jobs = games_[i]->jobs;
    if (jobs.kind == GameJobs::Kind::kInstall && view_ == View::kInstall && current_ == i) continue;
    if (jobs.kind != GameJobs::Kind::kDownload && jobs.kind != GameJobs::Kind::kUpdateCheck &&
        view_ == View::kSetup && current_ == i)
      continue;  // the setup screen moves on to the next step itself
    if (PollJobs(Games()[i], jobs)) {
      RefreshStates();
      // The startup check stays quiet unless it installed something (no release yet, offline...).
      if (jobs.quiet && !jobs.report.installed) {
        jobs.message.clear();
        jobs.message_is_error = false;
      }
      if (!jobs.message.empty()) SetToast(jobs.message, jobs.message_is_error);
      jobs.quiet = false;
    }
  }
}

void App::DropFile(const std::string& path) {
  if (view_ == View::kSetup) {
    StartPickedJob(*this, current_, SetupDropTarget(*this, current_), path);
    return;
  }
  if (view_ != View::kInstall) return;
  GameUi& u = *games_[current_];
  u.disc_path = path;
  StartInstall(Games()[current_], path, u.jobs);
}

// The launcher's own updates: the result of a check or install (shown on the Updates page), and, when updates are
// on, the new version found at startup installs by itself and the launcher restarts into it as soon as nothing
// else is going on (no game running, no download, no install, nothing open).
void App::PollSelfUpdate() {
  trg::UpdatesState& up = self_updates_;
  std::string error;
  if (const trg::Task::State st = up.task.Finish(&error); st != trg::Task::State::kIdle) {
    if (up.checking) {
      up.checking = false;
      up.message = st == trg::Task::State::kDone ? up.check.message : error.empty() ? "Cancelled." : error;
    } else if (up.installing) {
      up.installing = false;
      up.restart_ready = up.report.installed;
      up.message = up.report.installed ? up.report.message : error.empty() ? "Cancelled." : error;
      if (up.report.installed) up.check.found.reset();
    }
  }
  if (!launcher_settings_->GetBool("update_check", true)) return;
  if (!self_update_tried_ && !up.task.running() && trg::UpdateWaiting(up)) {
    self_update_tried_ = true;
    const trg::Release rel = *up.check.found;
    up.installing = true;
    up.message.clear();
    trg::InstallReport* out = &up.report;
    const trg::UpdaterConfig c = self_updater_;
    up.task.Start("Downloading version " + rel.version,
                  [c, rel, out](trg::Task& t) { return trg::InstallUpdate(t, c, rel, out); });
  }
  if (up.restart_ready && self_update_tried_ && !game_running() && !dash::ModalOpen()) {
    for (const auto& g : games_)
      if (g->jobs.task.running()) return;
    if (trg::RestartProgram()) Quit();
    else up.message = "Could not restart by itself. Close the launcher and start it again.";
    self_update_tried_ = false;  // once
  }
}

bool App::Frame() {
  if (options_.test_play >= 0 && !game_running()) return false;  // testing: the game closed
  // Testing: report the install or download result in install-test.txt or
  // download-test.txt and quit.
  for (int test : {options_.test_install, options_.test_download}) {
    if (test < 0 || test >= GameCount()) continue;
    GameJobs& jobs = games_[test]->jobs;
    if (jobs.task.running()) continue;
    PollJobs(Games()[test], jobs);
    const char* name = test == options_.test_install ? "/install-test.txt" : "/download-test.txt";
    FILE* f = std::fopen((LauncherDir() + name).c_str(), "w");
    if (f) {
      std::fprintf(f, "%s\nstate %d\nversion %s\n", jobs.message.c_str(), int(DetectState(Games()[test])),
                   InstalledVersion(Games()[test]).c_str());
      std::fclose(f);
    }
    return false;
  }
  art_->Poll();
  TickSteam();
  PollSelfUpdate();
  projects_->Poll();
  for (int i = 0; i < GameCount(); ++i) PollManage(i);
  HandlePickerResult(*this);
  shader_job_.Poll(ImGui::GetTime());
  if (view_ != drawn_view_) {
    dash::StartTransition();
    drawn_view_ = view_;
  }
  dash::BeginFrame(fonts_);
  switch (view_) {
    case View::kHome: DrawHome(*this); break;
    case View::kHub: DrawHub(*this, current_); break;
    case View::kSettings: DrawGameSettings(*this, current_); break;
    case View::kInstall: DrawInstall(*this, current_); break;
    case View::kCollection: DrawCollection(*this); break;
    case View::kProjects: DrawProjects(*this); break;
    case View::kSingleHome: DrawSingleHome(*this); break;
    case View::kSetup: DrawSetup(*this, current_); break;
    case View::kShaders: DrawShaders(*this, current_); break;
  }
  dash::EndFrame();
  Idle();
  return !quit_;
}

}  // namespace trg::hub
