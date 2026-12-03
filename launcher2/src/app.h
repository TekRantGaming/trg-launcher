// The collection launcher, drawn as a console style dashboard (dash.h):
//   Home      the games as tiles over the focused game's art
//   Game      one game's page: Play, its settings, achievements, saves
//   Settings  one game's own settings, in sections (each game has its own file)
//   Install   the step that copies the game's files from the player's copy
//   Collection settings for the launcher itself
//   Projects  Other TRG Projects (projects.h)
// and, for Layout::kSingleGame (launcher3), the one game's page as Home:
//   Setup     the game's own copy, then its title update and DLC (addons.h)
//   Shaders   the game building its shaders before it is played (shaders.h)
#pragma once

#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include <SDL.h>

#include <trg/launcher.h>
#include <trg/settings.h>
#include <trg/updater.h>

#include "achievements.h"
#include "art.h"
#include "dash.h"
#include "disc_finder.h"
#include "package_finder.h"
#include "game_settings.h"
#include "games.h"
#include "install.h"
#include "install_parts.h"
#include "projects.h"
#include "saves.h"
#include "shaders.h"
#include "steam_shortcut.h"

namespace trg::hub {

struct AppOptions {
  // testing: home, hub:<n>, game:<n>:<section>, install:<n>, settings, projects, setup:<n>[:tu|dlc], shaders:<n>
  std::string view = "home";
  int hover = -1;             // testing: start with this game focused on the home screen
  bool offline = false;       // no update checks or art downloads
  int frames = 45;            // testing: frames drawn before --screenshot saves
  int test_install = -1;      // testing: run the install of this game from test_iso (a disc image or package), then quit
  int test_play = -1;         // testing: start this game as Play does, quit when it closes
  int test_download = -1;     // testing: download (or update) this game, then quit
  std::string test_iso;
};

// What a settings screen remembers: the section and where each list is.
struct SettingsView {
  int section = 0;
  bool in_rows = false;
  std::array<dash::RowsState, 16> rows;
};

// One game's settings, jobs and screen state.
struct GameUi {
  int index = 0;
  std::unique_ptr<TomlSettings> settings;
  GameJobs jobs;
  std::string disc_path;          // chosen on the install screen
  GameAchievements achievements;  // loaded when first shown, again after the game closes
  SettingsView settings_view;
  dash::RowsState install_rows;
  // Saves and install work (back up, restore, delete, remove).
  trg::Task manage;
  std::string manage_result;
  bool manage_error = false;
  // The backups list, read again every few seconds while shown.
  std::vector<Backup> backups;
  double backups_read = -10.0;
};

class App {
 public:
  App(AppOptions options, UploadFn upload, SDL_Window* window);
  ~App();

  void Start();
  void Stop();
  bool Frame();  // false: quit
  void Idle();   // also while minimized (the game is running)
  void DropFile(const std::string& path);
  ImVec4 clear_color() const;

  // Used by the screens.
  GameState state(int game) const { return states_[game]; }
  void RefreshStates();
  void OpenHome(int focus_game = -1);
  void OpenHub(int game);
  void OpenGameSettings(int game, const char* section = nullptr);
  void OpenInstall(int game);
  void OpenCollection();
  void OpenProjects();
  // The single game layout's setup (also used by 2.0 for games with add-ons): the step `focus` is open.
  void OpenSetup(int game, PickFor focus = PickFor::kGame);
  // The shader screen; `start` starts building now.
  void OpenShaders(int game, bool start);
  void StartShaders(int game);
  ShaderJob& shader_job() { return shader_job_; }
  bool single() const { return Project().layout == Layout::kSingleGame; }
  // Play when the shaders need building: the shader screen first (unless the player turned that off or chose
  // Play anyway this time).
  bool ShadersWanted(int game) const;
  void SkipShadersThisTime(int game) { shaders_skipped_ = game; }
  static constexpr int kKingKong = 100;  // running_game() while King Kong Recompiled runs
  bool LaunchKingKong();
  Projects& projects() { return *projects_; }
  const Texture& logo() const { return logo_; }  // the collection's wordmark (tools/logo)
  void PrimaryAction(int game);  // Download / Install / Play
  const char* PrimaryLabel(int game) const;
  bool LaunchGame(int game);
  void Play(int game);  // shows the "how to come back" note first, unless the player turned it off
  bool game_running() const;
  int running_game() const { return running_game_; }
  void Quit() { quit_ = true; }
  bool quitting() const { return quit_; }
  GameUi& game_ui(int game) { return *games_[game]; }
  GameAchievements& achievements(int game);  // loads them the first time
  const std::vector<Backup>& backups(int game);
  void PollManage(int game);
  ArtCache& art() { return *art_; }
  UploadFn upload() const { return upload_; }
  DiscFinder& discs() { return discs_; }
  PackageFinder& packages() { return packages_; }
  trg::SettingsStore& launcher_settings() { return *launcher_settings_; }
  const trg::Fonts& fonts() const { return fonts_; }
  const AppOptions& options() const { return options_; }
  void SetToast(std::string text, bool error = false) { dash::Toast(text, error); }
  trg::UpdatesState& self_updates() { return self_updates_; }
  const trg::UpdaterConfig& self_updater() const { return self_updater_; }
  SettingsView& collection_view() { return collection_view_; }
  SDL_Window* window() const { return window_; }

  // Home's Discord and Steam buttons (steam_button.cpp): their marks, and Add to Steam as in King Kong
  // Recompiled (steam_shortcut.h).
  const Texture& discord_icon() const { return discord_icon_; }
  const Texture& steam_icon() const { return steam_icon_; }
  void OpenDiscord();
  void SteamPressed();             // adds the launcher to Steam, or opens Steam when it's there already
  std::string SteamLabel() const;  // what the button says

 private:
  struct SteamState {
    std::atomic<bool> checked{false};     // the check below has finished
    std::atomic<bool> available{false};   // Steam is installed and someone has signed in to it
    std::atomic<bool> in_library{false};  // this launcher is in the library (or was started from Steam)
    std::atomic<bool> busy{false}, done{false};
    std::atomic<int> phase{0};  // kSteamPhases
    steam::Result result;       // read once done
  };
  void StartSteamCheck();
  void PollSelfUpdate();
  void StartAddToSteam();
  void TickSteam();
  enum class View { kHome, kHub, kSettings, kInstall, kCollection, kProjects, kSingleHome, kSetup, kShaders };
  bool Launch(const std::string& exe, const std::string& dir, const std::vector<std::string>& args,
              const std::string& title,
              int index);
  AppOptions options_;
  UploadFn upload_;
  SDL_Window* window_;
  View view_ = View::kHome;
  View drawn_view_ = View::kHome;  // the screen drawn last frame (a change starts a transition)
  int current_ = 0;
  bool quit_ = false;
  std::vector<GameState> states_;
  std::vector<std::unique_ptr<GameUi>> games_;
  std::unique_ptr<trg::TextFileSettings> launcher_settings_;
  std::unique_ptr<ArtCache> art_;
  std::unique_ptr<Projects> projects_;
  Texture logo_;
  DiscFinder discs_;
  PackageFinder packages_;
  trg::Fonts fonts_;
  trg::UpdaterConfig self_updater_;
  trg::UpdatesState self_updates_;
  SettingsView collection_view_;
  Texture discord_icon_, steam_icon_;
  std::shared_ptr<SteamState> steam_;
  bool self_update_tried_ = false;  // the startup install of the launcher's own update (once)
  ShaderJob shader_job_;
  int shaders_skipped_ = -1;  // Play anyway was chosen for this game (until the launcher closes)
  // The running game.
  void* process_ = nullptr;
  int running_game_ = -1;
};

void ToggleFullscreen(SDL_Window* win);  // main.cpp
bool IsFullscreen(SDL_Window* win);
void SetFullscreen(SDL_Window* win, bool on);

// The screens (home.cpp, hub.cpp, settings_screen.cpp, install_screen.cpp).
void DrawHome(App& app);
void FocusGameOnHome(int game);
void FocusProjectsOnHome();
void DrawProjects(App& app);  // projects_screen.cpp
void FocusProject(int index);  // the project the Projects screen opens on
void DrawHub(App& app, int game);
void FocusHubPlay();
void DrawGameSettings(App& app, int game);
int FindGameSection(App& app, int game, const char* name);  // -1 when there is no such section
// The single game layout (launcher3): Home, setup and shader screens (single_home.cpp, setup_screen.cpp,
// shader_screen.cpp).
void DrawSingleHome(App& app);
void FocusSingleHomePlay();
void DrawSetup(App& app, int game);
void FocusSetup(App& app, int game, PickFor focus);
PickFor SetupDropTarget(App& app, int game);  // what a file dropped on the setup screen is for
void DrawShaders(App& app, int game);
// The game page's cards (hub.cpp), also on the single game Home.
void DrawAchievementsCard(App& app, int game, ImVec2 a, ImVec2 b);
void DrawNewsCard(App& app, int game, ImVec2 a, ImVec2 b);
void DrawSavesCard(App& app, int game, ImVec2 a, ImVec2 b);
void DrawInstall(App& app, int game);
void DrawCollection(App& app);

}  // namespace trg::hub
