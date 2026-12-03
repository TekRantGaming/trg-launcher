# TRG Launcher 3.0

The launcher for a project with **one game** (design A, "Spotlight", from [`concepts/`](concepts/README.md)). The
game's page is Home: its art, logo and status, Play, Settings, Saves and install and Add to Steam, cards for
achievements, what's new, shaders or add-ons and Discord, and the other TekRantGaming projects along the bottom.
Setup walks the player through their own copy, then the **title update** and **DLC** the port needs or can use,
then the **shader screen**, then Play.

![Home](docs/images/home.jpg)

| Setup: the title update | Setup: DLC |
| --- | --- |
| ![Title update](docs/images/setup-title-update.jpg) | ![DLC](docs/images/setup-dlc.jpg) |
| **Preparing shaders** | **Settings: Add-ons** |
| ![Shaders](docs/images/shaders.jpg) | ![Add-ons](docs/images/settings-addons.jpg) |

## 1.x, 2.0 or 3.0?

| | 1.x (`trg::launcher`) | 2.0 (`trg::launcher2`) | 3.0 (`trg::launcher3`) |
| --- | --- | --- | --- |
| For | a settings window before one game | a collection of games | one game |
| Home | your pages | game tiles along the bottom | the game itself, with Play first |
| You write | pages and rows, in code | one `ProjectConfig` | the same `ProjectConfig`, with one game |

3.0 is the 2.0 dashboard (`launcher2/src`, `trg::hub`) in its single game layout. It has the same `ProjectConfig`,
`GameInfo` and game side hooks, and the same installs, updates, settings, saves, achievements, Steam and Discord.
A fix in `launcher2/src` reaches both. Title updates, DLC and shader preparation are in 2.0 collections too: a
collection's game that lists them gets the setup screen from its Install button.

## Adding it to a project

1. Add this repository: `git submodule add https://github.com/TekRantGaming/trg-launcher.git third_party/trg-launcher`
2. Copy [`examples/single`](examples/single) (`project.cpp`, `launcher.rc`) and change every value in
   `project.cpp`. Read [launcher2/README.md](../launcher2/README.md) for the fields 2.0 already has (art, the
   copy's facts, releases, folders, Linux).
3. CMake:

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
     target_link_options(my_launcher PRIVATE /ENTRY:mainCRTStartup)
   endif()
   ```

4. `main`:

   ```cpp
   #include <trg/launcher3.h>

   int main(int argc, char** argv) { return trg::launcher3::Run(MyProject(), argc, argv); }
   ```

   `Run` sets `ProjectConfig::layout` to `Layout::kSingleGame` and keeps the first game. A 2.0 project with one game
   moves over by swapping `trg::hub::Run` for `trg::launcher3::Run`.

5. Add the game side hooks ([launcher2/game_side](../launcher2/game_side/README.md)), including `addons.cpp` and
   `shader_prepare.cpp` when the port uses them.

## What is new in the project file

| Field | Used for |
| --- | --- |
| `GameInfo::title_update` | the title update setup asks for straight after the game (below) |
| `GameInfo::dlc` | the DLC packs the port can use (below) |
| `GameInfo::prepares_shaders` | the game can build its shader cache before it is played: the shader screen |
| `ProjectConfig::news_url` | Home's What's new card; empty opens the repo's releases page |
| `GameInfo::extra_sections` | the game's own settings sections after Audio: choice rows (`ExtraChoice`) and on and off rows (`ExtraToggle`) bound to `<setting_prefix><key>`, or to `key` itself with `raw` (a runtime setting such as `user_language`). A section named like one of the launcher's own (`Display`, `Graphics`) adds its rows to the end of that one (Earthworm Jim HD's Language, Cheats, Frame counter and Multisampling) |
| `ProjectConfig::layout` | set by `trg::launcher3::Run`; 2.0 projects keep `kCollection` |

### Title updates

```cpp
game.title_update.name = "Title Update 2";
game.title_update.version = "1.0.2.0";     // the version it brings default.xex to: checked
game.title_update.required = true;         // Play waits for it (the default)
game.title_update.note = "The port is built on this update.";
game.title_update.copy_name = "TU_16L61V6_0000004000000.00000000000O1";  // shown, not checked
game.title_update.copy_size = "1,449,984 bytes";
game.title_update.copy_sha1 = "...";
```

A port recompiled from the updated executable needs the update. Keeping a build that works without it is harder
than requiring it, so `required` is on by default: setup asks for it straight after the game, Home says **Continue
setup** instead of Play until it is in, and the game state stays "Needs add-ons". The player gives the update as:

* the package (`TU_...` from `Content/0000000000000000/<title ID>/000B0000`), or a folder holding it (a USB stick's
  `Content` folder works), picked, dropped on the window, or found on the PC;
* or an already extracted update (a folder with `default.xexp`).

The launcher checks that it is an update (content type `0x000B0000`), that it is **this** game's (title ID), and
that its `default.xexp` brings the game to `version`. A wrong game or wrong version is refused with a message saying
which game or version it is.

### DLC

```cpp
game.dlc = {
    DlcInfo{"map_pack_1", "Map Pack 1", "Map Pack", nullptr, false, "Four new maps."},
    //      id            name          words in the display name   file name   required   one line
};
```

DLC is optional unless `required`. The player gives one package or a whole folder: every package of this game in it
that matches a listed pack is installed (by its exact file name when `file_name` is set, else by `match` words, or
the name, in the package's display name). Each one goes to `games/<id>/addons/dlc/<id>/` and is listed in
`games/<id>/addons.toml`, which `launcher2/game_side/shared/addons.cpp` reads for the game.

Settings gains an **Add-ons** section: what is installed, add or remove the title update and each pack.

## Robustness

Every change to the player's game files can be interrupted at any point (a crash, the power going off, the player
closing the window) without leaving a half changed game:

```
games/<id>/
  game/                           the game's files, with the title update's files over them
  game/.trg-title-update.toml     written LAST when the update is on (its version)
  addons/title-update/            a kept copy of the update, put back over a reinstalled game by itself
  addons/title-update.original/   the game's own files the update replaced
  addons/title-update.journal     the files being changed (only while a change runs, or after a crash)
  addons/dlc/<dlc id>/            each pack's files
  addons/dlc/<dlc id>.toml        written LAST when a pack is in
  addons.toml                     the list for the game
```

* **The title update is journaled.** The journal (state `applying`, `applied` or `removing`, and every file with
  whether the game had its own copy) is written before a file is touched. The game's own files are moved to
  `title-update.original/` before the update's files go in. If anything fails, the change is undone at once.
* **At start, `RecoverAddons` runs before anything else touches the game.** It finishes or undoes whatever a journal
  says was interrupted, and tells the player in a line.
* **Packages are extracted beside their folder (`.part`) and renamed into place**, so a pack is either fully in or
  not there.
* **Reinstalling the game keeps the update.** A disc or package reinstall forgets the update's changes (they are
  no longer true) and puts the kept copy back over the fresh files by itself.
* **Updates never touch add-ons.** `addons`, `addons.toml` and `shader-progress.txt` are protected paths for the
  updater.
* **A different update version** already on is taken off first, then the new one goes on.

`launcher3/tests/addons_test.cpp` covers this with packages it writes itself: package and xex reading, wrong game and
wrong version, install, remove, reinstall with the kept copy, recovery from installs cut short (at the start and
half way), extracted updates, DLC matching and DLC leftovers (71 checks; `ctest` runs it).

## Shaders

With `prepares_shaders`, the game builds its shader cache before it is first played for each version. Play opens the
shader screen, which starts the game with:

```
--<setting_prefix>prepare_shaders=true --<setting_prefix>shader_progress=<games/<id>/shader-progress.txt>
```

The game builds its cache, writes its progress, and exits with 0. The file is rewritten whole each time (through a
temporary file):

```
state = running | done | failed
stage = <what is happening now>
done = <n>
total = <n>
message = <why it failed, in words for the player>
step = <label>;<done>;<total>      one per step, in order
```

`launcher2/game_side/shared/shader_prepare.cpp` writes it for a ReXGlue port; wire its `ShaderProgress` into the
game where the graphics device exists. The screen shows the percentage, time left, the steps and a tip.

* **B stops** (the game is closed; it carries on from its cache next time).
* **A failure** offers Try again or Play anyway.
* **When it is done** the launcher stores `shaders_ready_<id> = <port version>|<title update version>` and starts
  the game. A new port version or a different title update asks again.

Settings gains a **Shaders** section: how many are ready and for which version, Rebuild shaders, and a Prepare
before playing switch (off: the game builds them as it plays).

## Testing

`build.bat` builds the example (`build\launcher3\examples\single\sneak_king_launcher.exe`), a test build with a
sample title update, two DLC packs and shaders (`trg_launcher3_test.exe`), a stand-in game (`trg_fake_game.exe`) and
the add-on tests (`trg_addons_test.exe`). Every 2.0 switch works (`--screenshot`, `--frames`, `--press`,
`--offline`, ...), plus:

| Switch | Does |
| --- | --- |
| `--view home` | the single game Home |
| `--view setup:0`, `setup:0:tu`, `setup:0:dlc` | setup, at its first step, the title update or DLC |
| `--view shaders:0` | the shader screen (starts the game in prepare mode) |
| `--view game:0:Add-ons`, `game:0:Shaders`, `game:0:Launcher` | a Settings section |
| `--drop <file or folder>` | as if it were dropped on the window (after the view opens) |
| `trg_addons_test --make-samples <folder>` | writes `game/`, `title-update/`, `dlc/` and `other-game-tu/` sample packages |

The stand-in game reads `TRG_FAKE_SHADER_TOTAL`, `TRG_FAKE_SHADER_SECONDS`, `TRG_FAKE_SHADER_HOLD_AT` (stop at that
percentage) and `TRG_FAKE_SHADER_FAIL`.

`.\launcher3\tools\screens.ps1` walks the test build through all of it (new, downloaded, needs the update, wrong
game's update, update in, DLC in, shaders, shaders failed, ready, settings) and saves 17 screens to
`build\launcher3\screens\`. `-Offline` uses the art an earlier run cached.

## What is in this folder

| Path | |
| --- | --- |
| `include/trg/launcher3.h` | `trg::launcher3::Run` and the type names |
| `examples/single/` | Sneak King as a single game project: `project.cpp`, `launcher.rc` |
| `tests/addons_test.cpp` | title update and DLC tests, and the sample packages |
| `tools/fake_game.cpp` | the stand-in game for the shader screen and Play |
| `tools/screens.ps1` | renders every 3.0 screen |
| `concepts/` | the three designs (A was chosen) |
| `docs/images/` | the pictures above |

The screens themselves are in `launcher2/src`: `single_home.cpp`, `setup_screen.cpp`, `shader_screen.cpp`, with
`addons.cpp` and `shaders.cpp` behind them.
