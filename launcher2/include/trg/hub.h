// TRG Launcher 2.0: a console style dashboard that launches one or more
// recompiled games. It started as the launcher of The Whopping Recompilation
// Collection and is built on the TRG Launcher 1.x library (settings stores,
// Xbox 360 disc reading, downloads and the updater).
//
// A project fills in one ProjectConfig (its games, names, art, links and
// release names) and calls trg::hub::Run from main. Everything else (home
// screen, game pages, settings, installs from the player's disc image or
// Xbox Live Arcade package, updates, achievements, saves, Add to Steam,
// Discord, Other TRG Projects) comes from the launcher.
// See launcher2/README.md.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>

namespace trg::hub {

// Where a game's files come from: the player's own copy.
enum class InstallSource {
  kDisc,     // an Xbox 360 disc image (.iso); its title ID is checked, then the disc is extracted
  kPackage,  // an Xbox Live Arcade package (the file in Content/<profile>/<title ID>/000D0000), or a folder it was
             // extracted to; the full game is always unlocked by the game's port, not here
};

// A title update (TU) from the player's own console: the package in Content/<profile>/<title ID>/000B0000, or a folder
// it was extracted to (with default.xexp). A port built against the updated game lists the update it was made with,
// and setup installs it straight after the game: its files go over the game's own (games/<id>/game), the originals
// are kept so it can be taken off again, and a kept copy goes back over a reinstalled game by itself. See addons.h.
struct TitleUpdateInfo {
  const char* name = nullptr;     // "Title Update 2"; nullptr: the game has no title update step
  const char* version = nullptr;  // the game version it brings default.xex to ("1.0.2.0"), checked; nullptr: any
  bool required = true;           // Play waits for it (ports usually need the update they were built against)
  const char* note = nullptr;     // one line on the setup page ("The port is built on this update.")
  // The tested file, for the setup page and the About section (nothing but `version` is checked).
  const char* copy_name = nullptr;  // "TU_16L61V6_0000004000000.00000000000O1"
  const char* copy_size = nullptr;  // "1,449,984 bytes"
  const char* copy_sha1 = nullptr;
};

// Downloadable content the port can use: a package from Content/<profile>/<title ID>/00000002. A package is matched
// to an entry by its file name or by words in its display name. Installed DLC is extracted to
// games/<id>/addons/dlc/<dlc id> and listed in games/<id>/addons.toml for the game (game_side/shared/addons.cpp).
struct DlcInfo {
  const char* id;                     // folder name: "map_pack_1"
  const char* name;                   // "Map Pack 1"
  const char* match = nullptr;        // words in the package's display name, case ignored; nullptr: `name`
  const char* file_name = nullptr;    // the package's file name (its content ID) when known: matched exactly
  bool required = false;              // DLC is usually optional
  const char* description = nullptr;  // one line on the setup page
};

// A section of a game's own settings, after the launcher's own ones (Earthworm Jim HD's Cheats): choice rows, then on
// and off rows, each a game side setting <setting_prefix><key> that the game reads (true / false for a toggle, the
// option's value for a choice). `raw` uses `key` as it is, for a runtime setting with no prefix ("user_language").
// Only the game knows what they do, so the launcher shows them as given. A section named like one of the launcher's
// own ("Display", "Graphics") adds its rows to the end of that one instead.
struct ExtraToggle {
  const char* label;           // "Infinite health"
  const char* help = nullptr;  // one line under it; nullptr: none
  const char* key = nullptr;   // the setting's name after the prefix: "cheat_health"
  bool def = false;
  bool raw = false;            // `key` is the whole name
};
struct ExtraOption {
  const char* value;  // "1": what is written
  const char* label;  // "English": what is shown
};
struct ExtraChoice {
  const char* label;           // "Language"
  const char* help = nullptr;  // one line under it; nullptr: none
  const char* key = nullptr;   // the setting's name after the prefix (or whole, with `raw`)
  const char* def = nullptr;   // the value when the setting is unset
  std::vector<ExtraOption> options = {};
  bool raw = false;
};
struct ExtraSection {
  const char* name;             // "Cheats"
  const char* intro = nullptr;  // a paragraph above the rows; nullptr: none
  std::vector<ExtraToggle> toggles = {};
  std::vector<ExtraChoice> choices = {};  // drawn before the toggles
};

struct GameInfo {
  const char* id;          // folder and settings name: "sneak_king" (games/<id>, <id>.toml, Documents/<id>)
  const char* title;       // "Sneak King"
  const char* exe;         // "sneak_king.exe" (also the ReXGlue app name, so its settings file is sneak_king.toml)
  const char* zip_folder;  // the folder inside its release zip, and the zip's name start ("SneakKing")
  uint32_t title_id;       // the Xbox 360 title ID the player's copy must have
  ImVec4 accent;           // the game's colour, used until its art arrives
  const char* tagline;     // one line under the title on its page
  InstallSource source;
  // Art from SteamGridDB's image server: the part after https://cdn2.steamgriddb.com/ ("grid/<hash>.png").
  int steamgriddb_id;      // https://www.steamgriddb.com/game/<id>: art is cached under this number
  const char* art_grid;    // 600 x 900 portrait card
  const char* art_hero;    // 1920 x 620 background
  const char* art_logo;    // transparent title logo
  // The copy the port was made with, shown on the install page and the About section. Only the title ID is checked,
  // so any good copy of the same game works.
  const char* copy_version;  // default.xex's version ("0.0.0.70")
  const char* copy_name;     // the tested image or package's file name
  const char* copy_size;     // "7,027,228,672 bytes"
  const char* copy_sha1;
  const char* copy_md5;
  const char* copy_crc32;
  const char* media_id;      // the execution info's media ID
  const char* installed_size;  // "about 1.6 GB"
  // The game turns its camera with the mouse itself (its own mouse look hook): its Keyboard and mouse section shows
  // <prefix>mouse_sensitivity and <prefix>mouse_invert_y instead of the runtime's mouse to stick sensitivity.
  bool own_mouse_look = false;
  // Several games can be one program on one disc (Angry Birds Trilogy holds Classic, Seasons and Rio). Each such game
  // names the same `folder`, which then takes the place of `id` in every path: games/<folder> (program and disc
  // files), <folder>.toml (settings), its saves, downloads and save backups. The disc, its add-ons and the shaders
  // are installed once for all of them. nullptr: the game's own id.
  const char* folder = nullptr;
  // Extra arguments Play passes to the game, separated by spaces ("--abt_start_game=rio"); nullptr for none.
  const char* launch_args = nullptr;
  // With Features::output_resolution: the picture heights (16:9) the game draws at by itself when its video mode asks
  // for them, separated by commas ("720,1080"); nullptr: 720 only. Other sizes use the runtime's draw scale. (The
  // game side must then keep the video mode the launcher writes; shared/render_quality.cpp sets 1280 x 720.)
  const char* native_heights = nullptr;
  // Add-ons from the player's own console, installed on the setup screen after the game (addons.h).
  TitleUpdateInfo title_update = {};
  std::vector<DlcInfo> dlc = {};
  // The game can build its shader cache before it is played (--<prefix>prepare_shaders): the launcher shows the
  // shader screen first and again after the game or its title update changes. See launcher3/README.md.
  bool prepares_shaders = false;
  // The game also writes <game dir>/cache/shaders/shader-manifest.txt after building them (one line per store
  // file: name, length, FNV-1a 64 of that many first bytes). The shaders then count as ready only while every
  // file still matches it, so a damaged or missing store is built again before the next Play.
  bool verifies_shaders = false;
  // More arguments for the game in its shader mode; "{dir}" becomes the game's folder (GameDir), for example a
  // throwaway save folder for a game that plays itself to build its shaders.
  std::vector<std::string> shader_args = {};
  // The game's own settings sections (ExtraSection), shown after Audio. Empty: none.
  std::vector<ExtraSection> extra_sections = {};
  // What the game does when its settings file has no "fullscreen" line (its own default), so the Display section
  // shows what the game will really do. A port that opens windowed by default sets false.
  bool fullscreen_default = true;
  // The frame rate the game ran at on the Xbox 360, named in Display's Frame rate help (Earthworm Jim HD: 60).
  int console_frame_rate = 30;
  // The game's languages, for a Language section in its settings: each value of the runtime's user_language
  // setting (the Xbox 360 system language: 1 English, 2 Japanese, 3 German, 4 French, 5 Spanish, 6 Italian...)
  // with the name the player sees. The first is the default. Empty: no Language section.
  std::vector<std::pair<std::string, std::string>> languages = {};
};

// A tile on the Other TRG Projects page. Art links are full URLs (usually SteamGridDB); "" draws a plain card.
struct OtherProject {
  const char* name;
  const char* owner;
  const char* repo;
  const char* grid_url;   // wide art for the tile
  const char* hero_url;   // background when focused ("" when there is none)
  bool installable = false;  // King Kong Recompiled only: downloads and starts from the page (Windows)
};

// The TekRantGaming ports as listed on King Kong Recompiled's Workshop page, with their art.
const std::vector<OtherProject>& TrgProjects();

// Settings rows that need the matching game side hooks (launcher2/game_side). Turn a feature off when the
// project's games do not have its hook, and its rows disappear.
struct Features {
  bool frame_rate = true;          // <prefix>frame_rate: the game paces itself (frame_stats.cpp)
  bool render_quality = true;      // <prefix>render_quality: upscaler modes (render_quality.cpp)
  bool controller_options = true;  // invert, camera sensitivity, deadzone, vibration, button remapping (input hook)
  bool achievement_toasts = true;  // the in game pop up and chime (achievement_toast.cpp)
  // With achievement_toasts off: the runtime draws the pop up and the game only plays the chime, so the
  // Achievements section has the Sound and Volume rows (<prefix>achievement_sound, <prefix>achievement_volume).
  bool achievement_chime = false;
  // One Resolution row instead of Window size and Render resolution: the size the game draws at and shows (its own
  // video mode for GameInfo::native_heights, the draw scale for the rest) and the window's size. The upscaler modes
  // scale from it too (game_side/shared/render_quality.cpp). Off: the two separate rows.
  bool output_resolution = true;
  // The Upscaler row (present_effect: AMD FSR 1, NVIDIA NIS). Off for a game on a runtime without them (ReXGlue SDK
  // v0.12 draws with bilinear only): the row goes, and Render resolution shows on its own.
  bool upscaler = true;
  // The Keyboard and mouse section (the runtime's keyboard and mouse controller emulation and key bindings). Off for
  // a controller only project.
  bool keyboard_mouse = true;
};

// How Home is laid out.
enum class Layout {
  kCollection,  // 2.0: the games as tiles, each with its own game page
  kSingleGame,  // 3.0 (launcher3): one game, its page is Home, with setup and shader screens
};

struct ProjectConfig {
  Layout layout = Layout::kCollection;  // trg::launcher3::Run sets kSingleGame

  // Names.
  std::string name;     // "The Whopping Recompilation Collection": window title, Steam shortcut, About
  std::string id;       // "whopping": the launcher's own settings file (<id>.txt) and temporary file names
  std::string window_title;  // the launcher window's title; "" uses name
  std::string version;  // "1.0.6": shown in the launcher and compared with releases by the self updater
  std::string home_line;  // under the logo on Home ("All 3 games in one collection"); "" for none
  std::string about;      // the About section's paragraph
  std::string made_by;    // install page: "Blitz Games for King Games, 2006"
  std::string console = "Xbox 360";
  std::string region;     // install page: "USA (NTSC)"; "" hides the row
  // The project's logo (PNG bytes), drawn at the top of Home. Make the header with tools/png_to_header.py.
  const unsigned char* logo_png = nullptr;
  size_t logo_png_size = 0;
  // Or the logo as a PNG file shipped beside the launcher ("art/logo.png", relative to its folder), used when there
  // is no logo_png: a large picture packed into the exe raises its antivirus scores.
  std::string logo_file;

  std::vector<GameInfo> games;

  // Releases (docs: two releases per version, see launcher2/README.md).
  std::string repo;                               // "TekRantGaming/whopping-recompilation-collection"
  std::string packages_tag_prefix = "packages-v";  // the release the launcher downloads from
  std::string launcher_zip;   // "WhoppingCollection": its update is <zip>-<version>-windows-x64.zip (Windows) or
                              // <zip>-<version>-linux-x86_64.AppImage (Linux)
  std::string launcher_exe;   // "whopping_launcher" (".exe" is added on Windows)
  std::string linux_data_folder;  // "whopping_collection": XDG_DATA_HOME/<this> holds the launcher's data on Linux

  // The contract with the games (launcher2/game_side).
  std::string setting_prefix = "port_";  // the games' own setting names start with this ("bk_frame_rate")
  std::string from_launcher_flag;        // passed to each game: "--bk_from_launcher=true" (return_to_launcher.cpp)
  std::string test_background_env;       // when set, windows stay where they open (test runs): "BK_TEST_BACKGROUND"
  std::string release_server_env;        // a fake release server for tests: "WHOPPING_RELEASE_SERVER"
  Features features;
  // The Frame rate row's choices, in order ("0" shows as No limit); the default is "60".
  std::vector<std::string> frame_rates = {"30", "60", "120", "144", "165", "240", "0"};

  // Links. An empty value hides its tile.
  std::string discord_url;     // "https://discord.gg/..."
  std::string steam_art_base;  // Add to Steam artwork folder URL, ending in "/": cover.png, wide.png, hero.png,
                               // logo.png and icon.png (raw.githubusercontent.com/<repo>/main/docs/steam/), or a
                               // folder beside the launcher that ships with it ("steam-art/")
  std::vector<OtherProject> other_projects = TrgProjects();
  // How many of other_projects keep their place at the front. The rest are shown in a new random order each time
  // the launcher starts. -1 keeps the whole list in the order given.
  int other_projects_pinned = -1;
  std::string news_url;  // Home's What's new card (3.0): "" = the repo's releases page

  // Portable: everything the launcher and its games write stays in one folder, never AppData, Documents or
  // ~/.local/share. On Windows that is the launcher's folder; on Linux a <linux_data_folder> folder beside the
  // AppImage (or beside the unpacked AppDir). Each game keeps its settings, saves, logs and caches in games/<id>,
  // which it is given as --app.root (ReXGlue v0.12 and newer). Off: the 2.0 places (Documents, XDG_DATA_HOME).
  bool portable = false;
  // RecompLauncher (recomplauncher.com, docs/ADD-SUPPORT.md): when it starts the launcher (RECOMPLAUNCHER=1), the
  // data goes in RECOMPLAUNCHER_DATA, nothing updates itself (RecompLauncher installs every release), and two
  // windowless modes serve its recomplauncher.json: --play starts the game at once and returns its exit code;
  // --prepare installs the player's files (--game=, --update=, --dlc=, ...) and prepares the shaders, printing
  // "progress <0..1> <text>" lines (main.cpp, recomp_launcher.cpp).
  bool recomplauncher = false;
};

// True when RecompLauncher started this launcher and the project supports it (ProjectConfig::recomplauncher).
bool UnderRecompLauncher();

// Runs the launcher until the player quits. Call once from main.
int Run(const ProjectConfig& config, int argc, char** argv);

// The project given to Run.
const ProjectConfig& Project();

}  // namespace trg::hub
