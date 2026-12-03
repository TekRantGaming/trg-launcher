// Title update and DLC tests (launcher2/src/addons.h), on packages this test writes itself: a small read-only STFS
// writer (one hash table, so up to 0xAA blocks) and a minimal XEX2 header with execution info.
//
//   trg_addons_test                    runs the tests (in games/addons_test_game beside the program)
//   trg_addons_test --make-samples <d> writes sample packages for the 3.0 example's test build:
//       <d>/game/default.xex (+ files)  a stand-in for an installed game (copy to games/sneak_king/game)
//       <d>/title-update/TU_SAMPLE_00000001, <d>/dlc/<two packages>, <d>/other-game-tu/TU_OTHER

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <trg/hub.h>
#include <trg/platform.h>

#include "addons.h"
#include "games.h"

namespace fs = std::filesystem;
using namespace trg::hub;

namespace {

int g_failed = 0, g_passed = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    if (cond) {                                                                  \
      ++g_passed;                                                                \
    } else {                                                                     \
      ++g_failed;                                                                \
      std::printf("FAILED line %d: %s\n", __LINE__, #cond);                      \
    }                                                                            \
  } while (0)
#define CHECK_OK(err)                                                            \
  do {                                                                           \
    const std::string e_ = (err);                                                \
    if (e_.empty()) {                                                            \
      ++g_passed;                                                                \
    } else {                                                                     \
      ++g_failed;                                                                \
      std::printf("FAILED line %d: %s -> %s\n", __LINE__, #err, e_.c_str());     \
    }                                                                            \
  } while (0)

// ------------------------------------------------------------- writers -----
void Be32(std::vector<uint8_t>& b, size_t at, uint32_t v) {
  b[at] = uint8_t(v >> 24);
  b[at + 1] = uint8_t(v >> 16);
  b[at + 2] = uint8_t(v >> 8);
  b[at + 3] = uint8_t(v);
}
void Be16(std::vector<uint8_t>& b, size_t at, uint16_t v) {
  b[at] = uint8_t(v >> 8);
  b[at + 1] = uint8_t(v);
}
void Le24(std::vector<uint8_t>& b, size_t at, uint32_t v) {
  b[at] = uint8_t(v);
  b[at + 1] = uint8_t(v >> 8);
  b[at + 2] = uint8_t(v >> 16);
}
void Be24(std::vector<uint8_t>& b, size_t at, uint32_t v) {
  b[at] = uint8_t(v >> 16);
  b[at + 1] = uint8_t(v >> 8);
  b[at + 2] = uint8_t(v);
}

uint32_t Version(int major, int minor, int build, int qfe) {
  return (uint32_t(major) << 28) | (uint32_t(minor) << 24) | (uint32_t(build) << 8) | uint32_t(qfe);
}

// A XEX2 header with only its execution info (enough for the launcher's readers).
std::string Xex(uint32_t title_id, uint32_t version, uint32_t base_version) {
  std::vector<uint8_t> b(0x200, 0);
  std::memcpy(b.data(), "XEX2", 4);
  Be32(b, 0x14, 1);
  Be32(b, 0x18, 0x00040006);
  Be32(b, 0x1C, 0x40);
  Be32(b, 0x40, 0x12345678);  // media ID
  Be32(b, 0x44, version);
  Be32(b, 0x48, base_version);
  Be32(b, 0x4C, title_id);
  return std::string(b.begin(), b.end());
}

// A read-only STFS package. `files`: path ("media/a.bin", one folder level at most) -> contents.
void WriteStfs(const fs::path& out, uint32_t content_type, uint32_t title_id, uint32_t version,
               const std::string& display_name, const std::map<std::string, std::string>& files) {
  constexpr uint32_t kBlock = 0x1000, kHeader = 0x971A, kBase = 0xA000;
  // The file table: folders first, then files.
  struct Entry {
    std::string name;
    bool dir;
    uint16_t parent;
    std::string data;
    uint32_t start = 0, blocks = 0;
  };
  std::vector<Entry> entries;
  std::map<std::string, uint16_t> dirs;
  for (const auto& [path, data] : files) {
    const size_t slash = path.find('/');
    if (slash != std::string::npos && !dirs.count(path.substr(0, slash))) {
      dirs[path.substr(0, slash)] = uint16_t(entries.size());
      entries.push_back({path.substr(0, slash), true, 0xFFFF, {}});
    }
  }
  uint32_t next = 1;  // block 0 holds the file table
  for (const auto& [path, data] : files) {
    const size_t slash = path.find('/');
    Entry e{slash == std::string::npos ? path : path.substr(slash + 1), false,
            slash == std::string::npos ? uint16_t(0xFFFF) : dirs[path.substr(0, slash)], data};
    e.blocks = uint32_t((data.size() + kBlock - 1) / kBlock);
    e.start = e.blocks ? next : 0;
    next += e.blocks;
    entries.push_back(e);
  }
  const uint32_t total = next;
  std::vector<uint8_t> b(size_t(kBase) + size_t(total + 1) * kBlock, 0);
  std::memcpy(b.data(), "LIVE", 4);
  Be32(b, 0x22C, 0xFFFFFFFF);  // one license: everyone, every bit
  Be32(b, 0x230, 0xFFFFFFFF);
  Be32(b, 0x234, 0xFFFFFFFF);
  Be32(b, 0x340, kHeader);
  Be32(b, 0x344, content_type);
  Be32(b, 0x358, version);
  Be32(b, 0x360, title_id);
  const size_t vd = 0x379;
  b[vd] = 0x24;
  b[vd + 2] = 1;  // read only
  b[vd + 3] = 1;  // file table: 1 block (LE16)
  Le24(b, vd + 5, 0);
  Be32(b, vd + 0x1C, total);
  Be32(b, 0x3A9, 0);  // STFS
  for (size_t i = 0; i < display_name.size() && i < 0x3F; ++i) b[0x411 + i * 2 + 1] = uint8_t(display_name[i]);
  // File table (block 0) and data.
  auto block_at = [&](uint32_t idx) { return size_t(kBase) + size_t(idx + 1) * kBlock; };
  auto hash = [&](uint32_t idx, uint32_t next_block) { Be24(b, kBase + idx * 0x18 + 0x15, next_block); };
  for (size_t i = 0; i < entries.size(); ++i) {
    const Entry& e = entries[i];
    const size_t at = block_at(0) + i * 0x40;
    std::memcpy(&b[at], e.name.data(), e.name.size());
    b[at + 0x28] = uint8_t(e.name.size() | (e.dir ? 0x80 : 0x40));
    Le24(b, at + 0x29, e.blocks);
    Le24(b, at + 0x2C, e.blocks);
    Le24(b, at + 0x2F, e.start);
    Be16(b, at + 0x32, e.parent);
    Be32(b, at + 0x34, uint32_t(e.data.size()));
    for (uint32_t k = 0; k < e.blocks; ++k) {
      std::memcpy(&b[block_at(e.start + k)], e.data.data() + size_t(k) * kBlock,
                  std::min<size_t>(kBlock, e.data.size() - size_t(k) * kBlock));
      hash(e.start + k, k + 1 < e.blocks ? e.start + k + 1 : 0xFFFFFF);
    }
  }
  hash(0, 0xFFFFFF);
  fs::create_directories(out.parent_path());
  std::ofstream f(out, std::ios::binary | std::ios::trunc);
  f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
}

void WriteFile(const fs::path& p, const std::string& data) {
  fs::create_directories(p.parent_path());
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  f << data;
}

std::string ReadFile(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}

constexpr uint32_t kTitle = 0x4D538802;

void WriteBaseGame(const fs::path& dir) {
  fs::remove_all(dir);
  WriteFile(dir / "default.xex", Xex(kTitle, Version(0, 0, 0, 70), Version(0, 0, 0, 70)));
  WriteFile(dir / "media" / "a.bin", "base-a");
  WriteFile(dir / "media" / "b.bin", "base-b");
}

void WriteTitleUpdate(const fs::path& file, int qfe, uint32_t title = kTitle) {
  WriteStfs(file, kContentTitleUpdate, title, Version(0, 0, 0, qfe), "Title Update 1",
            {{"default.xexp", Xex(title, Version(0, 0, 0, qfe), Version(0, 0, 0, 70))},
             {"media/a.bin", "tu-a"},
             {"media/new.bin", std::string(9000, 'n')}});  // three blocks
}

void WriteDlc(const fs::path& file, const std::string& name, const std::string& marker) {
  WriteStfs(file, kContentMarketplace, kTitle, Version(0, 0, 0, 1), name,
            {{"content/" + marker + ".pak", "dlc-" + marker}, {"info.txt", name}});
}

GameInfo TestGame() {
  GameInfo g = {"addons_test_game", "Addons Test Game", "addons_test_game.exe", "AddonsTest", kTitle,
                ImVec4(1, 1, 1, 1), "", InstallSource::kDisc, 0, "", "", "", "", "", "", "", "", "", "", ""};
  g.title_update.name = "Title Update 1";
  g.title_update.version = "0.0.0.71";
  g.title_update.required = true;
  g.dlc = {DlcInfo{"costume_pack", "Costume Pack"}, DlcInfo{"bonus_levels", "Bonus Levels", "Bonus Levels"}};
  return g;
}

// ---------------------------------------------------------------- tests -----
void Tests() {
  const GameInfo g = TestGame();
  const fs::path root = fs::u8path(GameDir(g)), game = fs::u8path(GameDataDir(g));
  const fs::path work = root / "test-input";
  fs::remove_all(root);
  WriteBaseGame(game);
  trg::Task task;

  // Readers.
  WriteTitleUpdate(work / "000B0000" / "TU_1", 71);
  const PackageInfo info = ReadPackageInfo((work / "000B0000" / "TU_1").u8string());
  CHECK(info.ok && info.content_type == kContentTitleUpdate && info.title_id == kTitle);
  CHECK(info.display_name == "Title Update 1");
  CHECK(VersionString(Version(1, 0, 2, 0)) == "1.0.2.0");
  CHECK(VersionString(Version(0, 0, 0, 71)) == "0.0.0.71");
  const XexInfo x = ReadXexInfo((game / "default.xex").u8string());
  CHECK(x.ok && x.title_id == kTitle && x.version == Version(0, 0, 0, 70));
  CHECK(FindAddonSources(work.u8string(), kTitle, kContentTitleUpdate).size() == 1);
  CHECK(FindAddonSources(work.u8string(), kTitle, kContentMarketplace).empty());

  // State before.
  CHECK(HasTitleUpdateStep(g) && HasAddonSteps(g));
  CHECK(!TitleUpdateInstalled(g));
  CHECK(RequiredAddonsMissing(g));

  // A title update for another game, and the wrong version, change nothing.
  WriteTitleUpdate(work / "other" / "TU_OTHER", 71, 0x41560817);
  std::string err = InstallTitleUpdate(task, g, (work / "other" / "TU_OTHER").u8string());
  CHECK(err.find("another game") != std::string::npos);
  WriteTitleUpdate(work / "old" / "TU_OLD", 72);
  err = InstallTitleUpdate(task, g, (work / "old" / "TU_OLD").u8string());
  CHECK(err.find("0.0.0.72") != std::string::npos);
  CHECK(ReadFile(game / "media" / "a.bin") == "base-a");
  CHECK(!fs::exists(game / "default.xexp"));
  CHECK(!fs::exists(root / "addons" / "title-update.part"));

  // Install: the update's files go over the game's, the originals are kept.
  CHECK_OK(InstallTitleUpdate(task, g, (work / "000B0000" / "TU_1").u8string()));
  std::string v;
  CHECK(TitleUpdateInstalled(g, &v) && v == "0.0.0.71");
  CHECK(!RequiredAddonsMissing(g));
  CHECK(ReadFile(game / "media" / "a.bin") == "tu-a");
  CHECK(ReadFile(game / "media" / "b.bin") == "base-b");
  CHECK(ReadFile(game / "media" / "new.bin").size() == 9000);
  CHECK(fs::exists(game / "default.xexp"));
  CHECK(ReadFile(root / "addons" / "title-update.original" / "media" / "a.bin") == "base-a");
  CHECK(TitleUpdateKept(g));
  CHECK(ReadFile(root / "addons.toml").find("installed = true") != std::string::npos);

  // Taking it off puts every original back.
  CHECK_OK(RemoveTitleUpdate(task, g, true));
  CHECK(!TitleUpdateInstalled(g));
  CHECK(ReadFile(game / "media" / "a.bin") == "base-a");
  CHECK(!fs::exists(game / "media" / "new.bin"));
  CHECK(!fs::exists(game / "default.xexp"));
  CHECK(!fs::exists(root / "addons" / "title-update.journal"));
  CHECK(TitleUpdateKept(g));  // keep_copy

  // An install cut short (the journal still says "applying") is undone at the next start.
  CHECK_OK(ReapplyTitleUpdate(task, g));
  CHECK(TitleUpdateInstalled(g));
  {
    std::string j = ReadFile(root / "addons" / "title-update.journal");
    j.replace(j.find("state = applied"), 15, "state = applying");
    WriteFile(root / "addons" / "title-update.journal", j);
    fs::remove(game / ".trg-title-update.toml");  // the marker is written last, so it is not there yet
  }
  CHECK(!RecoverAddons(g).empty());
  CHECK(!TitleUpdateInstalled(g));
  CHECK(ReadFile(game / "media" / "a.bin") == "base-a");
  CHECK(!fs::exists(game / "media" / "new.bin"));
  CHECK(!fs::exists(root / "addons" / "title-update.journal"));

  // Cut short half way: a.bin set aside but not yet replaced.
  CHECK_OK(ReapplyTitleUpdate(task, g));
  {
    std::string j = ReadFile(root / "addons" / "title-update.journal");
    j.replace(j.find("state = applied"), 15, "state = applying");
    WriteFile(root / "addons" / "title-update.journal", j);
    fs::remove(game / ".trg-title-update.toml");
    fs::remove(game / "media" / "a.bin");  // the update's a.bin was never copied in
  }
  RecoverAddons(g);
  CHECK(ReadFile(game / "media" / "a.bin") == "base-a");
  CHECK(!TitleUpdateInstalled(g));

  // A reinstalled game gets the kept update back.
  CHECK_OK(ReapplyTitleUpdate(task, g));
  ForgetTitleUpdateChanges(g);
  WriteBaseGame(game);
  CHECK(!TitleUpdateInstalled(g));
  CHECK_OK(ReapplyTitleUpdate(task, g));
  CHECK(TitleUpdateInstalled(g, &v) && v == "0.0.0.71");
  CHECK(ReadFile(game / "media" / "a.bin") == "tu-a");
  CHECK_OK(RemoveTitleUpdate(task, g));
  CHECK(ReadFile(game / "media" / "a.bin") == "base-a");
  CHECK(!TitleUpdateKept(g));

  // An extracted title update (a folder with default.xexp) works too.
  {
    const fs::path ex = work / "extracted_tu";
    WriteFile(ex / "default.xexp", Xex(kTitle, Version(0, 0, 0, 71), Version(0, 0, 0, 70)));
    WriteFile(ex / "media" / "a.bin", "tu-a-extracted");
    CHECK_OK(InstallTitleUpdate(task, g, ex.u8string()));
    CHECK(ReadFile(game / "media" / "a.bin") == "tu-a-extracted");
    CHECK_OK(RemoveTitleUpdate(task, g));
  }

  // DLC: every listed package in a folder, matched by display name; others are refused.
  WriteDlc(work / "00000002" / "AAAA0001", "Sneaky Costume Pack", "costume");
  WriteDlc(work / "00000002" / "AAAA0002", "Bonus Levels", "bonus");
  WriteDlc(work / "unknown" / "AAAA0003", "Soundtrack", "music");
  std::vector<std::string> installed;
  CHECK_OK(InstallDlc(task, g, (work / "00000002").u8string(), &installed));
  CHECK(installed.size() == 2);
  CHECK(DlcInstalled(g, g.dlc[0]) && DlcInstalled(g, g.dlc[1]));
  CHECK(DlcInstalledCount(g) == 2);
  CHECK(ReadFile(fs::u8path(DlcDir(g, g.dlc[0])) / "content" / "costume.pak") == "dlc-costume");
  const std::string manifest = ReadFile(root / "addons.toml");
  CHECK(manifest.find("[[dlc]]") != std::string::npos);
  CHECK(manifest.find("addons/dlc/bonus_levels") != std::string::npos);
  CHECK(manifest.find("license_mask = 0xFFFFFFFF") != std::string::npos);
  err = InstallDlc(task, g, (work / "unknown").u8string());
  CHECK(err.find("does not use") != std::string::npos);
  CHECK(MatchDlcPackage(g, "x/AAAA0001", "Sneaky Costume Pack") == &g.dlc[0]);
  CHECK(MatchDlcPackage(g, "x/AAAA0003", "Soundtrack") == nullptr);
  CHECK_OK(RemoveDlc(task, g, g.dlc[0]));
  CHECK(!DlcInstalled(g, g.dlc[0]));
  CHECK(!fs::exists(fs::u8path(DlcDir(g, g.dlc[0]))));

  // Leftovers of a DLC install cut short are cleared at start.
  fs::create_directories(fs::u8path(DlcDir(g, g.dlc[0]) + ".part"));
  fs::create_directories(fs::u8path(DlcDir(g, g.dlc[0])));  // a folder without its marker
  RecoverAddons(g);
  CHECK(!fs::exists(fs::u8path(DlcDir(g, g.dlc[0]) + ".part")));
  CHECK(!fs::exists(fs::u8path(DlcDir(g, g.dlc[0]))));
  CHECK(DlcInstalled(g, g.dlc[1]));

  // The title update needs the game first.
  fs::remove_all(game);
  err = InstallTitleUpdate(task, g, (work / "000B0000" / "TU_1").u8string());
  CHECK(err.find("first") != std::string::npos);

  fs::remove_all(root);
}

int MakeSamples(const fs::path& dir) {
  WriteBaseGame(dir / "game");
  WriteTitleUpdate(dir / "title-update" / "TU_SAMPLE_00000001", 71);
  WriteDlc(dir / "dlc" / "5845A7C3B1D2E0F9A8B7C6D5E4F3A2B1C0D9E8F701", "Sneak King Costume Pack", "costume");
  WriteDlc(dir / "dlc" / "5845A7C3B1D2E0F9A8B7C6D5E4F3A2B1C0D9E8F702", "Sneak King Bonus Levels", "bonus");
  WriteTitleUpdate(dir / "other-game-tu" / "TU_OTHER", 71, 0x41560817);
  std::printf("Samples written to %s\n", dir.u8string().c_str());
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 3 && std::strcmp(argv[1], "--make-samples") == 0) return MakeSamples(fs::u8path(argv[2]));
  Tests();
  std::printf("%d passed, %d failed\n", g_passed, g_failed);
  return g_failed ? 1 : 0;
}
