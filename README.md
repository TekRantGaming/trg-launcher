# TRG Launcher

**Three launchers live here, and all are kept.** Pick one per project:

| | |
| --- | --- |
| **[TRG Launcher 3.0](launcher3/README.md)** | The launcher for a project with one game: the game's page is Home, and setup walks the player through their copy, the title update and DLC the port needs or can use, then a shader preparation screen. It is the 2.0 dashboard in its single game layout, with the same project file. |
| **[TRG Launcher 2.0](launcher2/README.md)** | A console style dashboard for one game or a whole collection: game art, installs from the player's disc image or Xbox Live Arcade package, game and launcher updates, achievements, save backups, Add to Steam, Discord and Other TRG Projects. A project fills in one file. Made for The Whopping Recompilation Collection. |
| **TRG Launcher 1.x** (below) | The settings window before one game, embedded in the game's own ImGui frame or in its own window. You write its pages in code. |

![TRG Launcher 2.0](launcher2/docs/images/launcher-home.jpg)

## TRG Launcher 1.x

The pre-game launcher shared by TekRantGaming PC ports. It started life as the launchers in
[Outpost Kaloki X Recompiled](https://github.com/TekRantGaming/outpost-kaloki-x-recompiled) and the
[Super Mario Sunshine PC port](https://github.com/TekRantGaming/sms-pc-port). This repo turns that design into one
library, so a new port only describes its pages and gets the same launcher.

![Midnight theme, Graphics page](docs/images/graphics.jpg)

| Ocean theme + Sky header | Ember theme + Space header |
| --- | --- |
| ![Ocean](docs/images/ocean.jpg) | ![Ember](docs/images/ember.jpg) |

## What you get

- **The standard layout:** an animated header with the game's title and icon, sidebar pages, label-and-help rows with
  segmented buttons, combos and sliders, and the Quit / Save / pulsing **PLAY** footer.
- **Settings-bound widgets:** `Choice`, `Toggle`, `Combo`, `SliderInt`, `SliderFloat`, `InputText`, `KeyBindRow`,
  `FolderRow`, `ResetAllRow`, `LauncherVisibilityRow`. Each one reads and writes a key in a `SettingsStore`.
- **Settings stores:** `TextFileSettings` handles `key = value` files and keeps comments, `CallbackSettings` wraps
  engine cvars or anything else, and `MemorySettings` is for tests.
- **Install flow:** the green "Ready to play" / amber "Game files needed" status card, file drag-and-drop, a native
  file dialog on Windows, Linux and macOS, and a background `Task` with progress and Cancel for copies, extractions
  and downloads.
- **Behaviour players expect:** Enter plays, Esc quits, Ctrl+S saves, and Start on a controller plays. Pressing PLAY
  before the game is installed jumps to the install page and says why. "Show this launcher: Off / At startup" can be
  overridden by holding Shift.
- **Themes:** `Midnight` (green on space blue), `Ocean` (sunshine yellow on sea blue) and `Ember` (red on charcoal).
  `Theme::WithAccent()` recolours any of them.
- **Header scenes:** `Space` (stars and a planet), `SkyAndSea` (sun and waves), `Image` (a title-screen capture or key
  art), `Gradient`, or your own painter function.
- **From King Kong Recompiled (1.1):**
  - a themed **pop-up before Play** for settings the player should know about, such as a frame-rate warning
  - **restart detection** for settings that only apply at startup
  - an **achievements page** with Xbox 360-style cards and an unlocked / gamerscore summary
  - **Xbox 360 disc-image installs** (title ID check and extraction with progress)
  - **HTTPS downloads** and, for ReXGlue ports, a **shader pack** row that removes first-time shader pauses
  - game-side helpers: crash reports, 1 ms timers without power throttling, and a frame-time summary for logs
- **Updates (1.2):** an Updates page that installs new versions from the port's GitHub releases: stable and beta
  channels, a checked download, every listed file installed with undo if anything fails, the player's game, saves and
  settings never touched, and a first start check that fetches missing files. See [docs/UPDATER.md](docs/UPDATER.md)
  and `tools/make_update_files.py`.
- **Two ways to host it:**
  - *Embedded:* call `launcher.Frame()` inside the game's existing Dear ImGui frame. This suits ReXGlue titles such as
    OKX.
  - *Standalone:* `trg::RunStandalone()` opens its own SDL2 + OpenGL 3 window before the game starts. This suits ports
    without ImGui, such as SMS.

## Quick look

```cpp
#include "trg/headers.h"
#include "trg/launcher.h"
#include "trg/standalone.h"

trg::TextFileSettings settings("settings.txt");

trg::LauncherConfig config;
config.branding.title = "SUPER MARIO SUNSHINE";
config.branding.background = trg::headers::SkyAndSea();
config.theme = trg::Theme::Ocean();
config.settings = &settings;
config.pages = {
    {"Display", "Window, monitor and how the picture fits your screen.", [](trg::Ui& ui) {
       ui.Choice("Window mode", "F11 toggles fullscreen while playing.", "window_mode", "windowed",
                 {{"windowed", "Windowed"}, {"borderless", "Borderless"}, {"fullscreen", "Exclusive"}});
       ui.Toggle("VSync", "Stops tearing.", "vsync", true);
     }},
    {"About", "About this port.", [](trg::Ui& ui) {
       ui.LauncherVisibilityRow();
       ui.ResetAllRow();
     }},
};

trg::Launcher launcher(std::move(config));
if (trg::RunStandalone(launcher, {"Super Mario Sunshine - Launcher"}) == trg::Result::kPlay)
  StartGame();
```

## Using it in a game

Add it as a submodule and include it from CMake:

```bash
git submodule add https://github.com/TekRantGaming/trg-launcher.git third_party/trg-launcher
```

```cmake
set(TRG_LAUNCHER_STANDALONE ON)             # only if the game has no Dear ImGui window of its own
add_subdirectory(third_party/trg-launcher)
target_link_libraries(my_game PRIVATE trg::launcher)              # embedded
target_link_libraries(my_game PRIVATE trg::launcher_standalone)   # or its own window
```

See [docs/INTEGRATION.md](docs/INTEGRATION.md) for the full guide: ImGui and SDL2 from the parent project, embedding in
ReXGlue, cvar-backed settings, install pages and key bindings.

## Building the demo

The demo ([examples/demo/main.cpp](examples/demo/main.cpp)) uses every feature, and it is the template for a new
port's launcher.

```bash
build.bat
```

The script needs CMake, Ninja and Visual Studio 2022's C++ tools. It downloads Dear ImGui 1.92.9b and SDL 2.32.10. On
Linux or macOS, run `cmake -B build -G Ninja && cmake --build build`.

```bash
build\examples\demo\trg_launcher_demo.exe --theme ocean
```

You can also pass `--page N`, `--ready` (pretend the game is installed), `--screenshot out.ppm` and `--prompt` (press
PLAY at 60 FPS to show the before-Play pop-up) and `--update-preview` (the Updates page with a version waiting).

## Changes

- **3.0.0:** TRG Launcher 3.0 in [`launcher3/`](launcher3/README.md) (`trg::launcher3`, built when `TRG_LAUNCHER_3`
  is on): the single game layout (design A), title updates and DLC from the player's console with a journaled,
  crash safe install, and the shader screen. 2.0 gains the same add-ons and shaders through new `GameInfo` fields
  with defaults, so existing collections build and look unchanged. 1.x is unchanged.
- **2.0.0:** TRG Launcher 2.0 in [`launcher2/`](launcher2/README.md) (`trg::launcher2`, built when `TRG_LAUNCHER_2` is on):
  The Whopping Recompilation Collection's launcher as a template with one project file, with Xbox Live Arcade
  package installs from Trials: The Recompilation Collection. 1.x is unchanged and still the default; 1.x also gains
  a Back label for the quit button, mouse buttons in key capture, and B and the bumpers on a controller.
- **1.2.0:** the updater from King Kong Recompiled as a general module: `trg/updater.h`, the Updates rows, the
  packaging script `tools/make_update_files.py` and docs/UPDATER.md. Existing games build unchanged.
- **1.1.0:** features from King Kong Recompiled: `before_play` pop-ups, `restart_keys`, achievement cards,
  `trg/xbox360.h`, `trg/download.h`, `trg/shader_pack.h`, `trg/game_helpers.h` and `TRG_LAUNCHER_AUTOPLAY`. Existing
  games build unchanged.
- **1.0.0:** the launcher from Outpost Kaloki X and the Super Mario Sunshine port as one library.

## Requirements

- C++17
- Dear ImGui **1.92 or newer**. The library uses the 1.92 `PushFont(font, size)` API.
- For the standalone window: SDL2 and OpenGL 3.3

## License

The launcher's source code is licensed under the [**GNU General Public License version 3**](LICENSE) (GPL 3.0 only).

- **Additional permission** (section 7 of the GPL): you may combine this code, including the game side code in `launcher2/game_side`, with a game's recompiled code, the ReXGlue SDK and the other libraries a port uses, and share the result, even though they are under other licences. The GPL still applies to the launcher's own code.
- Versions released before this change stay available under the MIT licence they were released with.
- Third party code (Dear ImGui, SDL, stb and the bundled fonts) keeps its own licence.
