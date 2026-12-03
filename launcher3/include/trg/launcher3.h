// TRG Launcher 3.0: the launcher for a project with one game (design A, "Spotlight"). The game's page is Home:
// its art, logo and status, Play, Settings, Saves and install and Add to Steam, cards for achievements, what's new,
// shaders or add-ons and Discord, and the other TekRantGaming projects along the bottom. Setup walks the player
// through their own copy, the title update and DLC the port needs (or can use), then the shader screen.
//
// 3.0 is the 2.0 dashboard (launcher2, trg::hub) in its single game layout: the same ProjectConfig, GameInfo and
// game side contract, so a 2.0 project moves over by swapping trg::hub::Run for trg::launcher3::Run. Everything
// 3.0 adds (title updates, DLC, shader preparation) works in 2.0 collections too. See launcher3/README.md.
#pragma once

#include <trg/hub.h>

namespace trg::launcher3 {

using hub::DlcInfo;
using hub::ExtraSection;
using hub::ExtraToggle;
using hub::ExtraChoice;
using hub::ExtraOption;
using hub::Features;
using hub::GameInfo;
using hub::InstallSource;
using hub::OtherProject;
using hub::ProjectConfig;
using hub::TitleUpdateInfo;

// Runs the launcher until the player quits. `config.games` must hold exactly one game (more are ignored by the
// single game screens: use trg::hub::Run for a collection). Call once from main.
inline int Run(ProjectConfig config, int argc, char** argv) {
  config.layout = hub::Layout::kSingleGame;
  if (config.games.empty()) return 1;  // a project needs its game
  if (config.games.size() > 1) config.games.resize(1);
  return hub::Run(config, argc, argv);
}

}  // namespace trg::launcher3
