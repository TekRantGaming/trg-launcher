// Add-ons from the player's own console: a title update (TU) and downloadable content (DLC), installed after the
// game itself (GameInfo::title_update, GameInfo::dlc).
//
// Where things go (games/<id>/):
//   game/                         the game's files, with the title update's files over them
//   game/.trg-title-update.toml   written last when the update is on: its version (a reinstalled game has none)
//   addons/title-update/          a kept copy of the update's files, put back over a reinstalled game by itself
//   addons/title-update.original/ the game's own files the update replaced, so it can be taken off again
//   addons/title-update.journal   the list of files being changed (only while a change runs, or after a crash)
//   addons/dlc/<dlc id>/          each DLC package's files
//   addons/dlc/<dlc id>.toml      written last when a DLC is in: what it came from
//   addons.toml                   the list for the game (game_side/shared/addons.cpp reads it)
//
// Every change can be interrupted at any point (a crash, the power going off) without leaving a half changed game:
// the title update's journal is written before a file is touched, and RecoverAddons (called at start) puts the
// game's own files back from it. DLC is extracted beside its folder and renamed into place.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <trg/platform.h>

#include "games.h"

namespace trg::hub {

// Content types in an STFS header.
constexpr uint32_t kContentArcadeGame = 0x000D0000;
constexpr uint32_t kContentTitleUpdate = 0x000B0000;
constexpr uint32_t kContentMarketplace = 0x00000002;  // DLC

// An STFS package's header (LIVE, PIRS or CON). ok is false when the file is not one.
struct PackageInfo {
  bool ok = false;
  uint32_t content_type = 0;
  uint32_t title_id = 0;
  uint32_t version = 0;       // the header's version (a title update's: the version it brings the game to)
  uint32_t base_version = 0;
  std::string display_name;
};
PackageInfo ReadPackageInfo(const std::string& utf8_file);

// A default.xex or default.xexp's execution info. ok is false when it has none.
struct XexInfo {
  bool ok = false;
  uint32_t media_id = 0, version = 0, base_version = 0, title_id = 0;
};
XexInfo ReadXexInfo(const std::string& utf8_file);
std::string VersionString(uint32_t xex_version);  // "1.0.2.0"

// Something the player picked (or the finder found) that holds a title update or DLC for `title_id`.
struct AddonSource {
  std::string path;        // the package file, or an extracted title update's folder (with default.xexp)
  bool extracted = false;
  PackageInfo info;        // for an extracted folder: content type kContentTitleUpdate, version from the xexp
};
// The package itself, or the packages (and extracted title updates) a few folders down. `content_type` 0: both kinds.
// Packages of other games are left out; `other_title` gets the first one's title ID (for the message).
std::vector<AddonSource> FindAddonSources(const std::string& utf8_path, uint32_t title_id, uint32_t content_type,
                                          uint32_t* other_title = nullptr);

// The listed DLC a package is (by its file name, then by words in its display name), or nullptr.
const DlcInfo* MatchDlcPackage(const GameInfo& game, const std::string& utf8_path, const std::string& display_name);

// Folders and files (see the top of this file).
std::string AddonsDir(const GameInfo& game);
std::string DlcDir(const GameInfo& game, const DlcInfo& dlc);
std::string AddonsManifestPath(const GameInfo& game);

bool HasTitleUpdateStep(const GameInfo& game);  // the project lists a title update
bool HasAddonSteps(const GameInfo& game);       // a title update or any DLC
// The update is on the game's files; `version` gets its version ("" when unknown).
bool TitleUpdateInstalled(const GameInfo& game, std::string* version = nullptr);
bool TitleUpdateKept(const GameInfo& game);  // a copy is kept (it goes back over a reinstalled game)
bool DlcInstalled(const GameInfo& game, const DlcInfo& dlc);
int DlcInstalledCount(const GameInfo& game);
bool RequiredAddonsMissing(const GameInfo& game);  // Play waits: a required title update or DLC is not in

// The jobs below run on a trg::Task and return "" or a message for the player.

// Installs the title update at `utf8_path` (a package, a folder holding one, or an extracted folder): checks it is
// this game's and the version the port needs, keeps a copy, then puts it over the game's files (undone on failure).
// A different version already on is taken off first.
std::string InstallTitleUpdate(trg::Task& task, const GameInfo& game, const std::string& utf8_path);
// Puts the game's own files back. The kept copy goes too unless `keep_copy`.
std::string RemoveTitleUpdate(trg::Task& task, const GameInfo& game, bool keep_copy = false);
// Before the game's own files are replaced (a reinstall): drops the list of the update's changes, which would no
// longer be true, and the originals it kept.
void ForgetTitleUpdateChanges(const GameInfo& game);
// After the game's files were installed again: puts the kept update back over them (does nothing without one).
std::string ReapplyTitleUpdate(trg::Task& task, const GameInfo& game);
// Installs every DLC package for this game found at `utf8_path` that the project lists. `installed` gets their names.
std::string InstallDlc(trg::Task& task, const GameInfo& game, const std::string& utf8_path,
                       std::vector<std::string>* installed = nullptr);
std::string RemoveDlc(trg::Task& task, const GameInfo& game, const DlcInfo& dlc);
// At start, before anything else touches the game: finishes or undoes a change that was interrupted. Returns "" or
// a line saying what it did.
std::string RecoverAddons(const GameInfo& game);
// Writes addons.toml (also done by every job above).
void WriteAddonsManifest(const GameInfo& game);

}  // namespace trg::hub
