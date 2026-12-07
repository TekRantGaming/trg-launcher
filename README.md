<div align="center">

<img src="docs/images/readme/banner.jpg" alt="TRG Launcher: the drop-in launcher for recompiled and decompiled PC ports" width="100%">

### A finished, console style launcher for your recomp or decomp, in one submodule and one project file.

Players install the game from their own copy, add its title update and DLC, prepare shaders, change every setting,
update, and add it to Steam, all with a controller. You describe your game; the launcher does the rest.

[<img src="https://img.shields.io/badge/Get%20started-in%2010%20minutes-3fd17a?style=for-the-badge&labelColor=0b0d10" alt="Get started" height="40">](#quick-start)
&nbsp;
[<img src="https://img.shields.io/badge/AI%20prompt-copy%20%26%20paste-a78bfa?style=for-the-badge&labelColor=0b0d10" alt="Copy and paste prompt for your AI assistant" height="40">](#integrate-it-with-your-ai-assistant)
&nbsp;
[<img src="https://img.shields.io/badge/Discord-join%20us-5865F2?style=for-the-badge&logo=discord&logoColor=white&labelColor=0b0d10" alt="Join the Discord" height="40">](https://discord.gg/8eakYSvBZS)

[![Licence](https://img.shields.io/badge/licence-GPL%203.0-3fd17a?style=flat-square&labelColor=0b0d10)](#licence)
![C++17](https://img.shields.io/badge/C%2B%2B-17-5b7a8c?style=flat-square&labelColor=0b0d10)
![Dear ImGui](https://img.shields.io/badge/Dear%20ImGui-1.92%2B-5b7a8c?style=flat-square&labelColor=0b0d10)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Steam%20Deck-5b7a8c?style=flat-square&labelColor=0b0d10)
[![Stars](https://img.shields.io/github/stars/TekRantGaming/trg-launcher?style=flat-square&color=3fd17a&labelColor=0b0d10)](https://github.com/TekRantGaming/trg-launcher/stargazers)

**[The three launchers](#the-three-launchers)** &nbsp;·&nbsp; **[Quick start](#quick-start)** &nbsp;·&nbsp; **[Features](#features)** &nbsp;·&nbsp; **[Customise it](#make-it-yours)** &nbsp;·&nbsp; **[Game side](#the-game-side)** &nbsp;·&nbsp; **[Releases](#releases-and-updates)** &nbsp;·&nbsp; **[AI prompt](#integrate-it-with-your-ai-assistant)** &nbsp;·&nbsp; **[FAQ](#faq)** &nbsp;·&nbsp; **[Built with it](#built-with-trg-launcher)**

</div>

<br>

**TRG Launcher** is the launcher behind the TekRantGaming PC ports, made into a library any project can use. If you
are recompiling or decompiling a game for PC, you already have the hard part. This gives your players the rest: a
polished first screen that installs the game from **their own copy**, keeps it **updated**, explains every
**setting**, and gets out of the way when they press **Play**.

It is open source under the [GPL 3.0](#licence), with an extra permission so you can ship it beside a game's
recompiled code and the SDK it runs on.

<table>
<tr>
<td width="33%" valign="top">💿 <b>Installs from the player's copy</b><br>Disc images and Xbox Live Arcade packages, found on the PC or dropped on the window. The title ID is checked; nothing is downloaded from anywhere else.</td>
<td width="33%" valign="top">🧩 <b>Title updates and DLC</b><br>The update the port was built on as a required step, DLC as optional extras. Journaled and crash safe: a power cut never leaves a half changed game.</td>
<td width="33%" valign="top">⚡ <b>Shader preparation</b><br>A full screen with progress, time left and steps while the game builds its shaders, so it never stutters the first time an effect appears.</td>
</tr>
<tr>
<td valign="top">🎛️ <b>Every setting, explained</b><br>Display, graphics, upscalers, controller, keyboard and mouse with key binding, audio, achievements and saves. Each row says what it does.</td>
<td valign="top">🔄 <b>Updates itself</b><br>From your GitHub releases: the launcher and every game, checked against checksums, installed with undo, never touching saves or game files.</td>
<td valign="top">🎮 <b>Controller first</b><br>Built for the couch and the Steam Deck: every screen works with a controller, a keyboard or a mouse. Hold Back and Start in game to return.</td>
</tr>
<tr>
<td valign="top">🚂 <b>Add to Steam</b><br>One button adds a shortcut with your cover, hero, logo and icon, and sets Steam Input so the controller works.</td>
<td valign="top">🏆 <b>Achievements and saves</b><br>An achievements page from the game's own data with in game pop ups, plus save backups, restore and delete.</td>
<td valign="top">💬 <b>Your community</b><br>Discord, What's new, and your other projects on Home, each one a line in your project file or hidden.</td>
</tr>
</table>

<br>

<div align="center">

<a href="#the-three-launchers"><img src="docs/images/readme/versions.jpg" alt="Three launchers, one library: Version 1 (1.x), a settings window for any game; Version 2 (2.0), a dashboard for a collection; Version 3 (3.0), one game front and centre" width="100%"></a>
<sub><b>Version 1</b> for any game &nbsp;·&nbsp; <b>Version 2</b> for a collection &nbsp;·&nbsp; <b>Version 3</b> for one game &nbsp;·&nbsp; <a href="#the-three-launchers">see each one</a></sub>

<br><br>

<a href="#built-with-trg-launcher"><img src="https://img.shields.io/badge/Built%20with%20it-29%20projects%20from%205%20developers-3fd17a?style=for-the-badge&labelColor=0b0d10" alt="Built with TRG Launcher: 29 projects from 5 developers" height="36"></a>

</div>

<br>

## Contents

- [The three launchers](#the-three-launchers): [Version 1](#version-1-a-settings-window-for-any-game) · [Version 2](#version-2-a-dashboard-for-a-collection) · [Version 3](#version-3-one-game-front-and-centre) · [Which do I need?](#which-launcher-do-i-need)
- [Quick start](#quick-start): [3.0](#30-one-game) · [2.0](#20-a-collection) · [1.x](#1x-a-settings-window-for-any-game)
- [Features](#features)
- [Make it yours](#make-it-yours)
- [The game side](#the-game-side)
- [Title updates, DLC and shaders](#title-updates-dlc-and-shaders)
- [Releases and updates](#releases-and-updates)
- [Testing your launcher](#testing-your-launcher)
- [Integrate it with your AI assistant](#integrate-it-with-your-ai-assistant)
- [Requirements and building](#requirements-and-building)
- [FAQ](#faq)
- [Built with TRG Launcher](#built-with-trg-launcher) · [Changes](#changes) · [Licence](#licence) · [Credits](#credits)

## The three launchers

This repository holds three launchers, one for each kind of project. All three are maintained. Each is built on the
one before it: 2.0 is a program made from the 1.x library, and 3.0 is 2.0 laid out for a single game. A fix in one
reaches the others, and a project can move up a version later without starting again.

### Version 1: a settings window for any game

**1.x** (`trg::launcher`) is a settings window your game shows before it starts. You write its pages and
rows in C++: a sidebar of pages, a label and a line of help on every row, toggles, sliders, choices, key binding, an
install page and a Quit / Save / **PLAY** footer, with an animated header and three themes you can recolour. It
reads and writes your game's own settings, a `key = value` file or your engine's variables.

It runs in its own window (SDL2 and OpenGL 3) before the game creates its window, or inside a game that already draws
Dear ImGui. It has nothing tied to one console or recompiler, so it suits N64Recomp, XenonRecomp, PSXRecomp,
decompilations and source ports.

<div align="center">

<img src="docs/images/readme/versions/v1-outpost-play.jpg" alt="Version 1 in Outpost Kaloki X: the Play page" width="49%">
<img src="docs/images/readme/versions/v1-outpost-graphics.jpg" alt="Version 1 in Outpost Kaloki X: the Graphics page" width="49%">
<br>
<sub><b>Outpost Kaloki X</b>: the Play page, with the game's install state &nbsp;·&nbsp; Graphics, every row explained</sub>

<br><br>

<img src="docs/images/readme/versions/v1-simpsons-display.jpg" alt="Version 1 in The Simpsons Wrestling: the Display page" width="49%">
<img src="docs/images/readme/versions/v1-simpsons-controls.jpg" alt="Version 1 in The Simpsons Wrestling: the Controls page" width="49%">
<br>
<sub><b>The Simpsons Wrestling</b>: the same launcher in the game's own colours &nbsp;·&nbsp; Display and Controls</sub>

</div>

**Guide:** [docs/INTEGRATION.md](docs/INTEGRATION.md) &nbsp;·&nbsp; **Start from:** [`examples/demo/main.cpp`](examples/demo/main.cpp) &nbsp;·&nbsp; [Quick start](#1x-a-settings-window-for-any-game)

### Version 2: a dashboard for a collection

**2.0** (`trg::launcher2`) is a complete launcher program, made for The Whopping Recompilation
Collection. You do not write screens: you fill in one `ProjectConfig` (names, art, the copy each game needs, your
GitHub repository) and call `trg::hub::Run`. Home shows every game as a tile with its art. Each game gets its own
page with Play, achievements and saves, and the launcher installs it from the player's Xbox 360 disc image or Xbox
Live Arcade package. It also has a full Settings section, updates from your GitHub releases, Add to Steam,
Discord, and your other projects.

It was made for Xbox 360 games recompiled with ReXGlue: it writes the runtime's settings and starts each game as its
own program. PlayStation ports such as Muppet RaceMania use it too, installing from the player's disc image.

<div align="center">

<img src="docs/images/readme/versions/v2-angry-birds-home.jpg" alt="Version 2 in Angry Birds: The Re-Hatched Collection: Home with four games" width="49%">
<img src="docs/images/readme/versions/v2-trials-home.jpg" alt="Version 2 in Trials ReVolution Collection: Home with three games" width="49%">
<br>
<sub><b>Home</b>: every game in the collection &nbsp;·&nbsp; Angry Birds: The Re-Hatched Collection and Trials ReVolution Collection</sub>

<br><br>

<img src="docs/images/readme/versions/v2-trials-game.jpg" alt="Version 2: Trials Evolution's page, with Play, achievements and saves" width="49%">
<img src="docs/images/readme/versions/v2-muppet-game.jpg" alt="Version 2: Muppet RaceMania's page" width="49%">
<br>
<sub><b>A game's page</b>: Play, achievements, saves and what's new &nbsp;·&nbsp; Trials Evolution and Muppet RaceMania</sub>

<br><br>

<img src="docs/images/readme/versions/v2-trials-install.jpg" alt="Version 2: installing Trials Fusion from the player's own package" width="49%">
<img src="docs/images/readme/versions/v2-angry-birds-addons.jpg" alt="Version 2: Add-ons in Angry Birds Classic's settings" width="49%">
<br>
<sub><b>Install</b> from the player's own copy, checked against the known package &nbsp;·&nbsp; <b>Add-ons</b>: the title update and DLC</sub>

</div>

**Guide:** [launcher2/README.md](launcher2/README.md) &nbsp;·&nbsp; **Start from:** [`launcher2/examples/whopping`](launcher2/examples/whopping) &nbsp;·&nbsp; [Quick start](#20-a-collection)

### Version 3: one game, front and centre

**3.0** (`trg::launcher3`) is 2.0 laid out for a project with **one** game. Home is the game itself: its
art and logo, its status, and Play first, with cards for achievements, what's new, shaders and Discord, and your
other projects along the bottom. Setup walks the player through their own copy, then the **title update** the port
was built on and any **DLC**, with a journaled install that survives a crash or a power cut. Before the first Play,
it shows a **shader preparation** screen while the game builds its shader cache.

It uses the same `ProjectConfig` as 2.0 and adds a few fields. A 2.0 project with one game moves over by calling
`trg::launcher3::Run` instead of `trg::hub::Run`.

<div align="center">

<img src="docs/images/readme/versions/v3-earthworm-jim-home.jpg" alt="Version 3 in Earthworm Jim HD: Home, with the game's logo, status, Play and cards" width="100%">
<sub><b>Earthworm Jim HD</b>: Home is the game itself, with Play first</sub>

<br><br>

<img src="docs/images/readme/versions/v3-south-park-home.jpg" alt="Version 3 in South Park: Tenorman's Revenge: Home" width="49%">
<img src="docs/images/readme/versions/v3-outpost-home.jpg" alt="Version 3 in Outpost Kaloki X: Home" width="49%">
<br>
<sub><b>South Park: Tenorman's Revenge</b> and <b>Outpost Kaloki X</b>: the same Home, made from each game's art</sub>

<br><br>

<img src="docs/images/readme/versions/v3-earthworm-jim-setup.jpg" alt="Version 3: Setup, the player's copy of Earthworm Jim HD" width="49%">
<img src="docs/images/readme/versions/v3-outpost-setup-dlc.jpg" alt="Version 3: Setup, Outpost Kaloki X's downloadable content" width="49%">
<br>
<sub><b>Setup</b> walks the player through their copy, the title update and DLC &nbsp;·&nbsp; found on the PC, or dropped on the window</sub>

<br><br>

<img src="docs/images/readme/versions/v3-south-park-shaders.jpg" alt="Version 3: Preparing shaders for South Park: Tenorman's Revenge" width="49%">
<img src="docs/images/readme/versions/v3-outpost-addons.jpg" alt="Version 3: Add-ons in Outpost Kaloki X's settings" width="49%">
<br>
<sub><b>Preparing shaders</b> before the first Play &nbsp;·&nbsp; <b>Add-ons</b> in Settings: add, remove or reinstall</sub>

</div>

**Guide:** [launcher3/README.md](launcher3/README.md) &nbsp;·&nbsp; **Start from:** [`launcher3/examples/single`](launcher3/examples/single) &nbsp;·&nbsp; [Quick start](#30-one-game)

### Which launcher do I need?

| | **Version 1** (1.x) `trg::launcher` | **Version 2** (2.0) `trg::launcher2` | **Version 3** (3.0) `trg::launcher3` |
| --- | --- | --- | --- |
| **For** | any game, any engine | a collection of games | one game |
| **What it is** | a settings window shown before the game starts | a separate launcher program: game tiles on Home | a separate launcher program: the game's page is Home |
| **You write** | your pages and rows, in C++ | one `ProjectConfig` | one `ProjectConfig` |
| **Installs from** | your own install page, with helpers for Xbox 360 discs and downloads | Xbox 360 disc images and XBLA packages | the same, plus title updates and DLC |
| **Made for** | anything: N64Recomp, XenonRecomp, PSXRecomp, decomps, engine ports | ReXGlue (Xbox 360) recompilations, and PlayStation ports | ReXGlue (Xbox 360) recompilations |
| **Guide** | [docs/INTEGRATION.md](docs/INTEGRATION.md) | [launcher2/README.md](launcher2/README.md) | [launcher3/README.md](launcher3/README.md) |

**In short:**

- **An Xbox 360 game recompiled with ReXGlue?** Use **3.0** for one game, **2.0** for several.
- **Anything else** (another console, another recompiler, a decompilation, a source port)? Use **1.x**. If your
  game already draws Dear ImGui 1.92+, embed it in the game's frame. Otherwise open it in its own window before the
  game starts.

> [!TIP]
> 2.0 and 3.0 write their settings in the ReXGlue runtime's format and start the game as a separate program. For a
> runtime with a different settings system, 1.x with a `CallbackSettings` store over your own config is the shortest
> path today.

## Quick start

Every launcher starts the same way: add this repository to yours.

```bash
git submodule add https://github.com/TekRantGaming/trg-launcher.git third_party/trg-launcher
```

> [!NOTE]
> Pin a release tag in the submodule so launcher changes reach your game only when you choose to update it.

### 3.0: one game

1. Copy [`launcher3/examples/single`](launcher3/examples/single) into your project (`project.cpp`, `launcher.rc`).
2. Add it to CMake:

   ```cmake
   set(TRG_LAUNCHER_STANDALONE ON CACHE BOOL "" FORCE)
   set(TRG_LAUNCHER_BUILD_DEMO OFF CACHE BOOL "" FORCE)
   set(TRG_LAUNCHER_2 ON CACHE BOOL "" FORCE)
   set(TRG_LAUNCHER_3 ON CACHE BOOL "" FORCE)
   add_subdirectory(third_party/trg-launcher)

   add_executable(my_launcher WIN32 src/project.cpp src/launcher.rc)
   target_link_libraries(my_launcher PRIVATE trg::launcher3)
   target_compile_definitions(my_launcher PRIVATE PROJECT_VERSION="1.0.0" PROJECT_VERSION_COMMAS=1,0,0,0)
   if(MSVC)
     target_link_options(my_launcher PRIVATE /ENTRY:mainCRTStartup)  # a window program that starts at main()
   endif()
   ```

3. Describe your game:

   ```cpp
   #include <trg/launcher3.h>

   trg::launcher3::ProjectConfig MyProject() {
     trg::launcher3::ProjectConfig p;
     p.name = "My Game Recompiled";
     p.id = "my_game_recompiled";            // the launcher's settings file: my_game_recompiled.txt
     p.version = PROJECT_VERSION;
     p.about = "My Game for PC, a native recompilation of the Xbox 360 game. It needs your own copy.";

     trg::launcher3::GameInfo game = {
         "my_game", "My Game", "my_game.exe", "MyGame", 0x4D5307D1,    // id, title, exe, zip folder, title ID
         ImVec4(0.2f, 0.6f, 1.0f, 1.0f), "One line about it.",          // colour, tagline
         trg::launcher3::InstallSource::kDisc,                          // or kPackage (XBLA)
         1234567, "grid/....png", "hero/....png", "logo/....png",        // art from SteamGridDB
         "1.0.0.0", "My Game.iso", "7,000,000,000 bytes", "<sha1>", "<md5>", "<crc32>", "<media id>", "about 6 GB"};
     game.title_update.name = "Title Update 2";   // optional: see "Title updates, DLC and shaders"
     game.title_update.version = "1.0.2.0";
     p.games = {game};

     p.repo = "you/my-game-recompiled";          // updates come from its releases
     p.launcher_zip = "MyGameRecompiled";
     p.launcher_exe = "my_launcher";
     p.setting_prefix = "mg_";                   // the game side contract
     p.from_launcher_flag = "--mg_from_launcher=true";
     p.discord_url = "https://discord.gg/...";   // "" hides the card
     return p;
   }

   int main(int argc, char** argv) { return trg::launcher3::Run(MyProject(), argc, argv); }
   ```

4. Add the [game side hooks](#the-game-side) to your game, build, and run.

The full field list is in [`launcher2/include/trg/hub.h`](launcher2/include/trg/hub.h), and every 3.0 feature is in
[launcher3/README.md](launcher3/README.md).

### 2.0: a collection

The same steps with [`launcher2/examples/whopping`](launcher2/examples/whopping) (The Whopping Recompilation
Collection's own launcher) as the starting point. Leave `TRG_LAUNCHER_3` off, link `trg::launcher2`, and call
`trg::hub::Run`:

```cpp
#include <trg/hub.h>

int main(int argc, char** argv) { return trg::hub::Run(MyCollection(), argc, argv); }
```

`p.games` holds one `GameInfo` per game. See [launcher2/README.md](launcher2/README.md).

### 1.x: a settings window for any game

```cmake
set(TRG_LAUNCHER_STANDALONE ON)             # only when the game has no Dear ImGui window of its own
add_subdirectory(third_party/trg-launcher)
target_link_libraries(my_game PRIVATE trg::launcher_standalone)   # its own window
# target_link_libraries(my_game PRIVATE trg::launcher)            # or embedded in the game's ImGui frame
```

```cpp
#include "trg/headers.h"
#include "trg/launcher.h"
#include "trg/standalone.h"

int main(int argc, char** argv) {
  trg::TextFileSettings settings("settings.txt");   // your game's real key = value file

  trg::LauncherConfig config;
  config.branding.title = "MY GAME";
  config.branding.background = trg::headers::Space();
  config.theme = trg::Theme::Midnight().WithAccent(ImVec4(0.25f, 0.82f, 0.48f, 1.0f));
  config.settings = &settings;
  config.pages = {
      {"Display", "Window, monitor and how the picture fits your screen.", [](trg::Ui& ui) {
         ui.Choice("Window mode", "F11 switches while playing.", "window_mode", "windowed",
                   {{"windowed", "Windowed"}, {"borderless", "Borderless"}, {"fullscreen", "Fullscreen"}});
         ui.Toggle("VSync", "Stops tearing.", "vsync", true);
       }},
      {"About", "About this port.", [](trg::Ui& ui) {
         ui.LauncherVisibilityRow();
         ui.ResetAllRow();
       }},
  };

  trg::Launcher launcher(std::move(config));
  if (trg::RunStandalone(launcher, {"My Game - Launcher"}) != trg::Result::kPlay) return 0;
  settings.Load();   // pick up what the player chose
  return RunGame();
}
```

[`examples/demo/main.cpp`](examples/demo/main.cpp) uses every 1.x feature and is the best starting point. The
full guide, including embedding in a ReXGlue title, is [docs/INTEGRATION.md](docs/INTEGRATION.md).

## Features

### For players

| | 3.0 | 2.0 | 1.x |
| --- | :---: | :---: | :---: |
| Install from an Xbox 360 disc image (title ID checked, extracted with progress) | ✅ | ✅ | helpers |
| Install from an Xbox Live Arcade package, found on the PC or picked | ✅ | ✅ | |
| Title updates and DLC from the player's console, journaled and crash safe | ✅ | ✅ | |
| Shader preparation screen before the first Play | ✅ | ✅ | shader packs |
| Settings: display, graphics, upscalers, controller, keyboard and mouse, audio, saves | ✅ | ✅ | your pages |
| One Resolution row that sets the window, render size and upscalers together | ✅ | ✅ | |
| Key binding for keyboard and mouse | ✅ | ✅ | ✅ |
| Achievements page with in game pop ups and a chime | ✅ | ✅ | cards |
| Save backups, restore and delete | ✅ | ✅ | |
| Updates from GitHub releases: stable and beta, checked, with undo | ✅ | ✅ | ✅ |
| Add to Steam with artwork, Steam Input set for the controller | ✅ | ✅ | |
| Discord, What's new and your other projects on Home | ✅ | ✅ | |
| Full controller navigation | ✅ | ✅ | ✅ |
| Steps aside while the game runs; hold Back and Start in game to return | ✅ | ✅ | |
| A pop up before Play for settings players should know about | | | ✅ |
| Portable: everything beside the launcher, folder can be moved or deleted as one | ✅ | ✅ | |
| Windows and Linux (AppImage), Steam Deck | ✅ | ✅ | ✅ |

### For you

- **One project file** for 2.0 and 3.0. Names, art, releases, links and the game side contract all live in a
  `ProjectConfig`. No UI code to write.
- **Pages from rows** for 1.x: `Choice`, `Toggle`, `Combo`, `SliderInt`, `SliderFloat`, `InputText`, `KeyBindRow`,
  `FolderRow`, `ConfirmRow`, `ResetAllRow`, `LauncherVisibilityRow`, headings, sections, an install `StatusCard`
  and achievement grids. Each row reads and writes one key.
- **Settings stores** over what your game already reads: `TextFileSettings` for `key = value` files (comments are
  kept), `CallbackSettings` for engine cvars or anything else, `MemorySettings` for tests.
- **Background jobs** (`trg::Task`) with progress and Cancel, for copies, extractions and downloads.
- **Xbox 360 helpers**: `ReadXbox360TitleId`, `ExtractXbox360Disc`, an STFS package reader, and XEX version and
  media ID reading.
- **Downloads** (`HttpGet`, `DownloadFile`): WinHTTP on Windows and curl elsewhere.
- **Game side helpers** (`trg/game_helpers.h`): crash reports, 1 ms timers without power throttling, and frame
  time statistics for logs.
- **Scripted testing**: every screen can be opened, driven with controller presses and saved as a screenshot from
  the command line, without a display (see [Testing your launcher](#testing-your-launcher)).
- **Safe by design**: installs are extracted beside their target and renamed into place. The updater replaces only
  the files its release lists. A player's game files, saves and settings are protected paths.

## Make it yours

### 2.0 and 3.0

| What | Where | Notes |
| --- | --- | --- |
| Name, version, About text, region, developer | `ProjectConfig::name`, `version`, `about`, `region`, `made_by` | shown on Home, About and the install page |
| Your logo | `logo_png`, `logo_png_size` | a PNG compiled in: `python launcher2/tools/png_to_header.py logo.png src/logo_png.h kMyLogoPng` |
| Game art | `GameInfo::steamgriddb_id`, `art_grid`, `art_hero`, `art_logo` | from [SteamGridDB](https://www.steamgriddb.com) (no API key needed), cached and shown offline ([how to pick it](launcher2/README.md#game-art)) |
| Colour | `GameInfo::accent` | used until the art arrives |
| The copy you tested | `GameInfo::copy_version`, `copy_name`, `copy_size`, hashes, media ID | shown to players beside the install; only the title ID is checked |
| Links | `discord_url`, `news_url`, `steam_art_base` | an empty value hides its card or tile |
| Other projects strip | `other_projects` | the TekRantGaming list by default; your own list, or an empty one to hide it |
| Add to Steam artwork | `steam_art_base` | a folder URL holding `cover.png`, `wide.png`, `hero.png`, `logo.png`, `icon.png` ([sizes](launcher2/README.md#add-to-steam-artwork)) |
| Settings rows | `ProjectConfig::features` | turn off rows whose game side hook you have not added: `frame_rate`, `render_quality`, `controller_options`, `achievement_toasts`, `output_resolution` |
| Mouse look | `GameInfo::own_mouse_look` | when your game turns the camera with the mouse itself |
| Exe icon and version | your copy of `launcher.rc` | the icon, company and product names Windows shows |

### 1.x

| What | How |
| --- | --- |
| Theme | `Theme::Midnight()` (green on space blue), `Ocean()` (yellow on sea blue), `Ember()` (red on charcoal); `.WithAccent(colour)` recolours any of them |
| Header | `headers::Space()`, `SkyAndSea()`, `Image(&texture, &aspect)` for key art or a title screen, `Gradient(...)`, `Layers({...})`, or your own painter function |
| Title, subtitle and icon | `config.branding` |
| Fonts | `config.fonts`, or the system fonts by default |
| Pages | `config.pages`: a name, a one line blurb and a function that draws rows |
| A warning before Play | `config.before_play` returns a `PlayPrompt` with your buttons |
| Settings that need a restart | `config.restart_keys`; `Launcher::restart_needed()` after Play |
| When to show the launcher | `ShouldShowLauncher` with `LauncherVisibilityRow`; holding Shift always shows it |
| Footer | `config.hints`, `quit_label`, `note` |

## The game side

2.0 and 3.0 start your game as a separate program and talk to it through a small contract. The files in
[`launcher2/game_side`](launcher2/game_side/README.md) are the real hooks from shipped ReXGlue ports. Copy the ones
you need into your game, and rename their `bk_` setting prefix to your `setting_prefix`.

| The launcher | Your game |
| --- | --- |
| writes `games/<id>/<id>.toml` before Play | the ReXGlue runtime reads it at start (the app name must equal the game's `id`) |
| passes `from_launcher_flag` and `--game_data_root=games/<id>/game` | `return_to_launcher.cpp`: hold Back and Start, or Esc, to close the game and return |
| brings the game's window forward | `game_window.cpp` |
| shows achievements from `achievements.toml` | `achievements_export.cpp` writes it from the game's own data on its first run |
| sets frame rate, upscaler and controller options | `frame_stats.cpp`, `render_quality.cpp`, `input_options.cpp` (turn a `Features` flag off if you skip one) |
| starts the game in shader preparation mode | `shader_prepare.cpp` writes the progress file, then the game exits |
| installs title updates and DLC | `addons.cpp` reads `addons.toml`; your port mounts the DLC folders |

1.x needs no game side: it runs inside your game's process and writes your game's own settings.

## Title updates, DLC and shaders

Many ports are built against a title update, and some can use DLC. Both come from the player's own console.

```cpp
game.title_update.name = "Title Update 2";
game.title_update.version = "1.0.2.0";   // the version it brings default.xex to: checked
game.title_update.required = true;       // the default: Play waits for it

game.dlc = {
    trg::launcher3::DlcInfo{"map_pack_1", "Map Pack 1", "Map Pack", nullptr, false, "Four new maps."},
};

game.prepares_shaders = true;            // the game can build its shader cache before it is played
```

- **Title updates** are required by default. Keeping a port working without the update it was built on is more work
  than asking for it. The launcher checks the package is an update for this game and brings it to the right
  version. It puts the files over the game's with a journal and keeps the originals, so it can be taken off again.
  It also puts the update back by itself after a reinstall.
- **DLC** is optional unless you say so. A whole `Content` folder can be dropped in at once, and every pack you list
  is matched by file name or by words in its name.
- **Interrupted at any point** (a crash, a power cut), the launcher finishes or undoes the change at its next
  start. 71 automated checks cover this.
- **Shaders**: the launcher starts the game with `--<prefix>prepare_shaders=true` and shows the progress file the game
  writes. It asks again for a new port version or title update.

All three work in 2.0 collections too. Details and the progress file format are in
[launcher3/README.md](launcher3/README.md).

## Releases and updates

The launcher updates itself and every game from your project's GitHub releases. Players download one zip. The
launcher downloads the parts it needs from a second release:

| Release | Tag | Holds |
| --- | --- | --- |
| for players (latest) | `v1.0.0` | `MyGame-v1.0.0-windows-x64.zip`: the portable launcher with the game in `games/` |
| for the launcher (never latest) | `packages-v1.0.0` | the launcher's own update, each game's zip, the Linux AppImage, `SHA256SUMS.txt` |

Package every zip with [`tools/make_update_files.py`](tools/make_update_files.py), so an update replaces exactly the
release's files and never the player's own.

> [!IMPORTANT]
> **Ship the updater in your first public release.** An updater already in players' hands can never be fixed by an
> update, so the first one has to be right. [docs/UPDATER.md](docs/UPDATER.md) has the rules and the lessons behind
> them.

## Testing your launcher

2.0 and 3.0 have switches for scripted checks, with no window shown:

| Switch | Does |
| --- | --- |
| `--screenshot out.bmp` | draws in a hidden window, saves the last frame and quits |
| `--view home`, `settings`, `projects`, `game:<n>:<section>`, `install:<n>` | the screen to start on |
| `--view setup:<n>[:tu\|:dlc]`, `shaders:<n>` | the 3.0 setup steps and the shader screen |
| `--press down,right,a` | controller presses, one after another |
| `--drop <file or folder>` | as if it were dropped on the window |
| `--offline` | no downloads or update checks; cached art still shows |
| `--test-install <n> <file>`, `--test-play <n>` | install or start a game and quit |

For 1.x, `TRG_LAUNCHER_AUTOPLAY=1` presses Play by itself, and the demo takes `--page`, `--theme`, `--ready` and
`--screenshot`. [`launcher3/tools/screens.ps1`](launcher3/tools/screens.ps1) renders every 3.0 screen using a
stand-in game and sample packages, so you can see all of it without a real port.

## Integrate it with your AI assistant

Using Claude Code, Cursor, Copilot, Codex, or a local model with access to your project? Copy the prompt below into
it from the root of your project. It looks at your project first and tells you which launcher fits before it changes
anything. Then it adds the launcher, wires it to your game's real settings, builds it and checks every screen.

<details open>
<summary><b>The prompt</b> (use the copy button on the block)</summary>

```text
Integrate TRG Launcher (https://github.com/TekRantGaming/trg-launcher) into this project as its PC launcher.
Work in this order and stop to ask me whenever a step needs a decision only I can make.

1. SURVEY (change nothing yet). Find and tell me:
   - the language, build system and platforms (the launcher needs C++17 and CMake),
   - how the game starts (main/WinMain) and whether it already draws Dear ImGui, and which version,
   - where the game reads its settings: the file and its format, or its cvars, and the real setting names,
   - whether this is an Xbox 360 game recompiled with ReXGlue, and whether it is one game or several,
   - how players supply the game's files today (disc image, package, folder),
   - whether releases are published on GitHub, and the repository name.

2. ADD THE LAUNCHER:
   git submodule add https://github.com/TekRantGaming/trg-launcher.git third_party/trg-launcher
   Then read these files from it before writing any code: README.md, CLAUDE.md, and the guide for the launcher
   you will use (docs/INTEGRATION.md for 1.x; launcher2/README.md for 2.0; launcher3/README.md and
   launcher2/README.md for 3.0; launcher2/game_side/README.md for 2.0 and 3.0).

3. CHOOSE, and tell me which and why before you continue:
   - 3.0 (trg::launcher3): one Xbox 360 game recompiled with ReXGlue. A separate launcher program.
   - 2.0 (trg::launcher2): several such games in one collection.
   - 1.x (trg::launcher): anything else. Embedded (trg::launcher) if the game already draws Dear ImGui 1.92 or
     newer, otherwise in its own window (trg::launcher_standalone, TRG_LAUNCHER_STANDALONE ON) before the game
     creates its window.

4. IMPLEMENT.
   For 3.0 or 2.0:
   - Copy launcher3/examples/single (3.0) or launcher2/examples/whopping (2.0) into this project: project.cpp and
     launcher.rc. Replace EVERY value with this project's own. No example game names, IDs, art, hashes or
     repositories may remain. Leave a field empty, with a TODO comment, rather than guess it.
   - Add the CMake lines from the guide (TRG_LAUNCHER_STANDALONE, TRG_LAUNCHER_2 and, for 3.0, TRG_LAUNCHER_3 ON;
     link trg::launcher3 or trg::launcher2; PROJECT_VERSION; /ENTRY:mainCRTStartup on MSVC).
   - Pick a short setting_prefix for this project. Copy the game side files the game needs from
     launcher2/game_side into the game's sources, rename their bk_ prefix to it, and set from_launcher_flag to
     match. Turn off each ProjectConfig::features flag whose hook you did not add.
   - Set title_update, dlc and prepares_shaders only if this port really uses them, and tell me what you set.
   For 1.x:
   - Start from examples/demo/main.cpp. Make one page per area of real settings (display, graphics, audio,
     controls, ...). Bind every row to a setting name the game ALREADY reads, through TextFileSettings for a
     key = value file or CallbackSettings for cvars or another format. Never invent a setting the game ignores.
   - Add an install page only if players must supply files. Use trg/xbox360.h for Xbox 360 discs.
   - Give it this game's look: a Theme with WithAccent(...), and a header (a scene from trg/headers.h, or the
     game's key art through headers::Image).
   - Add the updater (trg/updater.h, docs/UPDATER.md) only if releases are on GitHub.

5. RULES:
   - Do not edit anything inside third_party/trg-launcher. Everything project specific goes in this project's
     files. Tell me about any change the launcher itself would need, so I can suggest it upstream.
   - Dear ImGui must be 1.92 or newer. Do not name functions ReplaceFile, CreateWindow or DrawText inside
     namespace trg (they clash with windows.h).
   - Never add game files, keys or copyrighted assets to the repository.
   - The launcher is GPL 3.0 with an extra permission to combine it with a game's recompiled code and the SDK it
     runs on. Keep its LICENSE and THIRD_PARTY_NOTICES.md with any build you share.

6. VERIFY:
   - Build the project and fix every error and new warning.
   - 2.0 or 3.0: render each screen without showing a window, and look at the images, for example
     my_launcher --offline --view home --screenshot home.bmp --frames 90
     and also --view settings, --view game:0:Display, and for 3.0 --view setup:0. Check that nothing says
     "Sneak King" or "Whopping", that the text fits, and that the art loads when online.
   - 1.x: open each page once (TRG_LAUNCHER_AUTOPLAY=1 tests the Play path) and check that a setting changed in
     the launcher is the one the game reads.
   - Start the game from the launcher once and confirm it receives its settings.

7. REPORT: list the files you added or changed, a table of every launcher row and the game setting it controls,
   and what is left for me: SteamGridDB art IDs, Add to Steam artwork, the logo PNG, the hashes of the copy I
   tested, the Discord link and the release names.
```

</details>

> [!TIP]
> Smaller local models work best one step at a time. Paste the prompt, let it finish the survey and the choice, then
> say "continue with step 4".

## Requirements and building

- **C++17** and **CMake 3.20+**, with Ninja and MSVC (Visual Studio 2022) on Windows, or GCC or Clang on Linux.
- **Dear ImGui 1.92 or newer** (`PushFont(font, size)`). It is downloaded if your project does not provide one.
- **SDL2 and OpenGL 3.3** for the standalone window and for 2.0 and 3.0. SDL2 is downloaded if not found.

Build this repository on its own, with the 1.x demo, the 2.0 and 3.0 examples and the tests:

```bash
build.bat                                    # Windows
cmake -B build -G Ninja && cmake --build build   # Linux
ctest --test-dir build                       # the tests
```

| CMake option | Default | |
| --- | --- | --- |
| `TRG_LAUNCHER_STANDALONE` | ON at the top level | the SDL2 + OpenGL 3 window (`trg::launcher_standalone`) |
| `TRG_LAUNCHER_2` / `TRG_LAUNCHER_3` | ON at the top level | build 2.0 / 3.0 (3.0 needs 2.0) |
| `TRG_LAUNCHER_IMGUI_TARGET` | empty | reuse your game's ImGui target |
| `TRG_LAUNCHER_IMGUI_DIR`, `TRG_LAUNCHER_IMGUI_HAS_BACKENDS` | | where your ImGui backends live, or that your target already builds them |
| `TRG_LAUNCHER_FETCH_DEPS` | ON | allow downloading ImGui and SDL2 |
| `TRG_LAUNCHER_BUILD_DEMO`, `TRG_LAUNCHER2_BUILD_EXAMPLE`, `TRG_LAUNCHER3_BUILD_EXAMPLE` | ON at the top level | the demo, examples and tests |

As a submodule, everything except `TRG_LAUNCHER_FETCH_DEPS` is off until you turn it on.

## FAQ

<details>
<summary><b>Is it only for Xbox 360 games?</b></summary>

No. 1.x works with any C++ game: it shows your pages before the game starts and writes your settings. 2.0 and 3.0
are made for Xbox 360 ports recompiled with ReXGlue today, because their installer reads Xbox 360 discs and packages
and they write the ReXGlue runtime's settings. PlayStation and other ports use 1.x.
</details>

<details>
<summary><b>Does the launcher download or ship any game files?</b></summary>

No. Players install from their own disc image, package, title update and DLC. The launcher checks the title ID
before it extracts anything. Art comes from SteamGridDB's public image server.
</details>

<details>
<summary><b>Can I change how it looks?</b></summary>

Yes: your logo, art, colour, links and settings rows in 2.0 and 3.0, and themes, headers, fonts and every page in
1.x. If you need something the project file cannot do, open an issue or a pull request. Improvements go into the
launcher so every project gets them.
</details>

<details>
<summary><b>My game is closed source. Can I use it?</b></summary>

The launcher is GPL 3.0. Its additional permission lets you combine it with a game's recompiled code, the ReXGlue
SDK and the other libraries a port uses, and share the result. The launcher's own code, and your changes to it,
stay under the GPL. Read the [Licence](#licence) section and the [LICENSE](LICENSE) file for the exact terms.
</details>

<details>
<summary><b>Does it work on the Steam Deck and Linux?</b></summary>

Yes. Every screen works with a controller. The launcher builds with Clang on Linux and ships in an AppImage; see
[launcher2/README.md](launcher2/README.md#linux) for the layout.
</details>

<details>
<summary><b>How do I update the launcher in my project?</b></summary>

`git -C third_party/trg-launcher fetch --tags && git -C third_party/trg-launcher checkout <tag>`, rebuild, and
check your screens with `--screenshot`. Existing API calls keep working: new options are added with defaults.
</details>

## Built with TRG Launcher

<div align="center">

<img src="docs/showcase/trg-launcher-showcase.jpg" alt="Built with TRG Launcher: 12 projects from TRG Studios and 17 from other developers, each with its box art and developer" width="100%">

</div>

29 public projects from 5 developers use TRG Launcher. The full list, with a link to each repository, is in
[docs/showcase/PROJECTS.md](docs/showcase/PROJECTS.md).

<details>
<summary><b>TRG Studios (12)</b></summary>

- [Earthworm Jim HD](https://github.com/TekRantGaming/earthworm-jim-hd-recompiled)
- [The Incredible Hulk](https://github.com/TekRantGaming/incredible-hulk-recompiled)
- [Trials ReVolution Collection](https://github.com/TekRantGaming/Trials-ReVolution-Collection): Trials HD, Evolution and Fusion, with their DLC
- [Angry Birds: The Re-Hatched Collection](https://github.com/TekRantGaming/angry-birds-re-hatched-collection): four games in one launcher
- [Cartoon Network Racing](https://github.com/TekRantGaming/cartoon-network-racing-recompiled)
- [The Whopping Recompilation Collection](https://github.com/TekRantGaming/whopping-recompilation-collection): Sneak King, Big Bumpin' and PocketBike Racer, where 2.0 began
- [The Simpsons Wrestling](https://github.com/TekRantGaming/simpsons-wrestling-recompiled)
- [Muppet RaceMania](https://github.com/TekRantGaming/muppet-racemania-recompiled)
- [AVP Evolution PC Edition](https://github.com/TekRantGaming/avp-evolution-pc-edition)
- [South Park: Let's Go Tower Defense Play!](https://github.com/TekRantGaming/south-park-tower-defense-recompiled)
- [South Park: Tenorman's Revenge](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled)
- [Outpost Kaloki X](https://github.com/TekRantGaming/outpost-kaloki-x-recompiled), where 1.x began
</details>

<details>
<summary><b>Other developers (17)</b></summary>

- **saulob:** [Dragon's Crown Pro](https://github.com/saulob/dragons-crown-pro-pc), [Odin Sphere Leifthrasir](https://github.com/saulob/odin-sphere-leifthrasir-pc), [13 Sentinels: Aegis Rim](https://github.com/saulob/13-sentinels-aegis-rim-pc), [God of War: Sons of Sparta](https://github.com/saulob/god-of-war-sons-of-sparta-pc), [Alienation](https://github.com/saulob/alienation-pc), [Super Street Fighter II Turbo HD Remix](https://github.com/saulob/ssf2t-hd-remix-recompiled), [Crackdown](https://github.com/saulob/crackdown-xbox360-recompiled), [Geometry Wars: Retro Evolved 2](https://github.com/saulob/geometry-wars-retro-evolved-2-recompiled), [Hard Corps: Uprising](https://github.com/saulob/hard-corps-uprising-recompiled), [TMNT: Turtles in Time Re-Shelled](https://github.com/saulob/tmnt-turtles-in-time-reshelled-recompiled), [Jurassic Park: Trespasser](https://github.com/saulob/jurassic-park-trespasser-recomp), [Marvel Ultimate Alliance Bundle](https://github.com/saulob/marvel-ultimate-alliance-bundle-recompiled), [El Chavo Kart](https://github.com/saulob/el-chavo-kart-recompiled) and [Shadow of the Beast](https://github.com/saulob/shadow-of-the-beast-pc)
- **GaetanVigner:** [Crackdown Rewrite](https://github.com/GaetanVigner/CrackdownRewrite)
- **GrayRats:** [Armored Core V](https://github.com/GrayRats/ArmoredcoreV-Port)
- **omenhachi:** [Geometry Wars 2 PC Plus](https://github.com/omenhachi/geometry-wars-2-pc-plus)
</details>

Using it in your project? Open a pull request that adds it to [PROJECTS.md](docs/showcase/PROJECTS.md) and the
picture ([showcase.html](docs/showcase/showcase.html)).

## Changes

- **3.0.0:** TRG Launcher 3.0 in [`launcher3/`](launcher3/README.md): the single game layout, title updates and DLC
  from the player's console with a journaled, crash safe install, and the shader preparation screen. 2.0 gains the
  same add-ons and shaders through new fields with defaults, so existing collections build and look unchanged.
- **2.0.0:** TRG Launcher 2.0 in [`launcher2/`](launcher2/README.md): The Whopping Recompilation Collection's
  launcher as a template with one project file, with Xbox Live Arcade package installs. 1.x gains a Back label,
  mouse buttons in key capture, and B and the bumpers on a controller.
- **1.2.0:** the updater (`trg/updater.h`), the Updates rows, `tools/make_update_files.py` and
  [docs/UPDATER.md](docs/UPDATER.md).
- **1.1.0:** pop ups before Play, restart detection, achievement cards, Xbox 360 disc installs, downloads, shader
  packs and game side helpers.
- **1.0.0:** the launchers of Outpost Kaloki X and the Super Mario Sunshine PC port as one library.

## Licence

The launcher's source code is licensed under the [**GNU General Public License version 3**](LICENSE) (GPL 3.0 only).

- **Additional permission** (section 7 of the GPL): you may combine this code, including the game side code in
  `launcher2/game_side`, with a game's recompiled code, the ReXGlue SDK and the other libraries a port uses, and
  share the result, even though they are under other licences. The GPL still applies to the launcher's own code.
- Versions released before this change stay available under the MIT licence they were released with.
- Third party code keeps its own licence: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- **TekRantGaming**: design, the launcher and its ports.
- The STFS package reader is from [**Trials HD Recompiled**](https://github.com/snufflyyy/trials-hd-recompiled) by
  snufflyyy (MIT).
- [**Dear ImGui**](https://github.com/ocornut/imgui) (MIT), [**SDL**](https://github.com/libsdl-org/SDL) (zlib) and
  [**stb**](https://github.com/nothings/stb) (MIT or public domain).
- [**Noto Sans**](https://fonts.google.com/noto/specimen/Noto+Sans) for the Linux build (SIL Open Font License 1.1).
- Game art is shown from [**SteamGridDB**](https://www.steamgriddb.com) and stays its artists' work.
- The [**ReXGlue SDK**](https://github.com/rexglue/rexglue-sdk), which 2.0 and 3.0 ports run on, built on the work of
  [**Xenia**](https://github.com/xenia-project/xenia) and [**XenonRecomp**](https://github.com/hedge-dev/XenonRecomp).
- The lessons in the [Xbox 360 recomp playbook](https://github.com/TekRantGaming/xbox360-recomp-playbook).

> [!NOTE]
> **AI disclosure:** this launcher was made almost entirely with Claude Code (Anthropic). The repository owner
> directed and tested the work; the AI did the code, tools and documentation.

> [!IMPORTANT]
> This project is not affiliated with or endorsed by Microsoft, Xbox, Valve, Steam or Discord. It contains no game
> code or assets. Game names and art in the screenshots belong to their owners and appear only to show the launcher
> working.
