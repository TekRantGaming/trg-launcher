// A TRG Launcher 3.0 project: one game. Everything specific to the project is in this one file. Copy it (with
// CMakeLists.txt and launcher.rc) to start a new project, then change every value. See launcher3/README.md.
//
// The example is Sneak King on its own (its facts and art are the real ones from the Whopping collection). Built
// with TRG_LAUNCHER3_SAMPLE_ADDONS (the test build, trg_launcher3_test), it also lists a sample title update, two
// sample DLC packs and shader preparation, so every 3.0 screen can be tried with the test packages that
// launcher3/tests/addons_test.exe --make-samples writes. A real project lists only what its port really uses.

#include <trg/launcher3.h>

namespace {

trg::launcher3::ProjectConfig SneakKing() {
  using trg::launcher3::DlcInfo;
  using trg::launcher3::GameInfo;
  using trg::launcher3::InstallSource;

  trg::launcher3::ProjectConfig p;
  p.name = "Sneak King Recompiled";
  p.id = "sneak_king_recompiled";
  p.version = PROJECT_VERSION;  // from CMake
  p.about = "Sneak King for PC, a native recompilation of the Xbox 360 game. It needs your own disc.";
  p.made_by = "Blitz Games for King Games, 2006";
  p.region = "USA (NTSC)";

  // The game: the same fields as a 2.0 collection's game (trg/hub.h). Art from SteamGridDB.
  GameInfo game = {
      "sneak_king", "Sneak King", "sneak_king.exe", "SneakKing", 0x4D538802,
      ImVec4(0.93f, 0.62f, 0.10f, 1.0f), "Deliver the goods without being seen.", InstallSource::kDisc,
      5315547, "grid/1acc3f304807556a4aa25c38b681210b.png", "hero/77161957d9238f826b23a955f6a0b5ce.png",
      "logo/27c3025bb610524e6fc37870205dd0e7.png",
      "0.0.0.70", "Burger King Sneak King.iso", "7,027,228,672 bytes", "BDE18507EBF74060D43625BE8CE2B20C604DAF3E",
      "74C91928178C93D81C9077D74331FBFD", "D1C0F3FE", "5D787B9D", "about 1.6 GB"};
  game.own_mouse_look = true;

#if defined(TRG_LAUNCHER3_SAMPLE_ADDONS)
  // A port built against a title update lists it: setup asks for it straight after the game, and Play waits for it
  // while `required`. `version` is the game version the update brings default.xex to (checked against the update's
  // default.xexp). The copy facts are shown on the setup page.
  game.title_update.name = "Title Update 1";
  game.title_update.version = "0.0.0.71";
  game.title_update.required = true;
  game.title_update.note = "The port is built on this update, so it is part of setup.";
  game.title_update.copy_name = "TU_SAMPLE_00000001";
  game.title_update.copy_size = "45,056 bytes";
  // DLC the port can use: matched by words in each package's display name (or its exact file name). Optional
  // unless `required`.
  game.dlc = {
      DlcInfo{"costume_pack", "Costume Pack", "Costume Pack", nullptr, false, "Three extra outfits for the King."},
      DlcInfo{"bonus_levels", "Bonus Levels", "Bonus Levels", nullptr, false, "Four delivery routes after the story."},
  };
  // The game can build its shaders before it is played (game_side/shared/shader_prepare.cpp).
  game.prepares_shaders = true;
#endif
  p.games = {game};

  // Releases (the same two-release scheme as 2.0: see launcher2/README.md).
  p.repo = "TekRantGaming/sneak-king-recompiled";
  p.packages_tag_prefix = "packages-v";
  p.launcher_zip = "SneakKingRecompiled";
  p.launcher_exe = "sneak_king_launcher";
  p.linux_data_folder = "sneak_king_recompiled";

  // The game side contract (launcher2/game_side).
  p.setting_prefix = "bk_";
  p.from_launcher_flag = "--bk_from_launcher=true";
  p.test_background_env = "BK_TEST_BACKGROUND";
  p.release_server_env = "SNEAK_KING_RELEASE_SERVER";

  // Links. An empty value hides its button or card.
  p.discord_url = "https://discord.gg/8eakYSvBZS";
  p.steam_art_base = "https://raw.githubusercontent.com/TekRantGaming/whopping-recompilation-collection/main/docs/steam/";
  // p.other_projects is the TRG list (trg::hub::TrgProjects()) unless set here; p.news_url "" opens the releases.
  return p;
}

}  // namespace

int main(int argc, char** argv) { return trg::launcher3::Run(SneakKing(), argc, argv); }
