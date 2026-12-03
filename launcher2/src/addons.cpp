#include "addons.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>

#include "stfs_package.h"

namespace trg::hub {
namespace fs = std::filesystem;

namespace {

uint32_t Be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

std::string Lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
  return s;
}

std::string Utf8(const fs::path& p) {
  auto s = p.generic_u8string();
  return std::string(s.begin(), s.end());
}

fs::path PathOf(const std::string& utf8) { return fs::u8path(utf8); }

bool Exists(const fs::path& p) {
  std::error_code ec;
  return fs::exists(p, ec);
}

// ------------------------------------------------------------ small files -----
// key = "value" lines (a tiny part of TOML: enough for the launcher's own markers).
std::string Quote(const std::string& v) {
  std::string out = "\"";
  for (char c : v) {
    if (c == '"' || c == '\\') out += '\\';
    if (c == '\n' || c == '\r') continue;
    out += c;
  }
  return out + "\"";
}

std::string Unquote(std::string v) {
  while (!v.empty() && (v.back() == ' ' || v.back() == '\r' || v.back() == '\t')) v.pop_back();
  if (v.size() >= 2 && v.front() == '"' && v.back() == '"') {
    std::string out;
    for (size_t i = 1; i + 1 < v.size(); ++i) {
      if (v[i] == '\\' && i + 2 < v.size()) ++i;
      out += v[i];
    }
    return out;
  }
  return v;
}

struct KeyValues {
  std::vector<std::pair<std::string, std::string>> items;
  std::string Get(const std::string& key) const {
    for (const auto& [k, v] : items)
      if (k == key) return v;
    return {};
  }
};

bool ReadKeyValues(const fs::path& file, KeyValues* out) {
  std::ifstream f(file, std::ios::binary);
  if (!f) return false;
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#' || line[0] == '[') continue;
    const size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    std::string key = line.substr(0, eq);
    while (!key.empty() && key.back() == ' ') key.pop_back();
    size_t v = eq + 1;
    while (v < line.size() && line[v] == ' ') ++v;
    out->items.push_back({key, Unquote(line.substr(v))});
  }
  return true;
}

// Written to <file>.tmp and renamed over the file, so a reader never sees half of it.
bool WriteTextAtomic(const fs::path& file, const std::string& text) {
  std::error_code ec;
  fs::create_directories(file.parent_path(), ec);
  fs::path tmp = file;
  tmp += ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << text;
    f.flush();
    if (!f) return false;
  }
  fs::rename(tmp, file, ec);
  if (ec) {
    fs::remove(tmp, ec);
    return false;
  }
  return true;
}

// Every regular file under `dir`, as paths relative to it (forward slashes), sorted.
std::vector<std::string> ListFiles(const fs::path& dir) {
  std::vector<std::string> out;
  std::error_code ec;
  for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator();
       it.increment(ec)) {
    std::error_code ec2;
    if (it->is_regular_file(ec2)) out.push_back(Utf8(fs::relative(it->path(), dir, ec2)));
  }
  std::sort(out.begin(), out.end());
  return out;
}

std::string CopyOneFile(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  fs::create_directories(to.parent_path(), ec);
  fs::path part = to;
  part += ".part";
  if (!fs::copy_file(from, part, fs::copy_options::overwrite_existing, ec))
    return "Could not copy " + Utf8(from.filename()) + ": " + ec.message();
  fs::rename(part, to, ec);
  if (ec) {
    std::error_code ignored;
    fs::remove(part, ignored);
    return "Could not put " + Utf8(to.filename()) + " in place: " + ec.message();
  }
  return {};
}

// Copies a folder's files, counting bytes on the task.
std::string CopyFolder(trg::Task& task, const fs::path& from, const fs::path& to) {
  const std::vector<std::string> files = ListFiles(from);
  long long total = 0, done = 0;
  std::error_code ec;
  for (const std::string& f : files) total += static_cast<long long>(fs::file_size(from / fs::u8path(f), ec));
  for (const std::string& f : files) {
    if (task.cancelled()) return "Cancelled.";
    const std::string err = CopyOneFile(from / fs::u8path(f), to / fs::u8path(f));
    if (!err.empty()) return err;
    done += static_cast<long long>(fs::file_size(from / fs::u8path(f), ec));
    task.Progress(done, total);
  }
  return {};
}

// --------------------------------------------------------------- paths -----
fs::path KeptDir(const GameInfo& g) { return PathOf(AddonsDir(g) + "/title-update"); }
fs::path KeptInfo(const GameInfo& g) { return PathOf(AddonsDir(g) + "/title-update.toml"); }
fs::path StagingDir(const GameInfo& g) { return PathOf(AddonsDir(g) + "/title-update.part"); }
fs::path OriginalDir(const GameInfo& g) { return PathOf(AddonsDir(g) + "/title-update.original"); }
fs::path JournalFile(const GameInfo& g) { return PathOf(AddonsDir(g) + "/title-update.journal"); }
fs::path Marker(const GameInfo& g) { return PathOf(GameDataDir(g) + "/.trg-title-update.toml"); }
fs::path DlcMarker(const GameInfo& g, const DlcInfo& d) { return PathOf(DlcDir(g, d) + ".toml"); }

// --------------------------------------------------------------- journal -----
// The title update's list of changed files. state: applying (being put on; undone at start), applied (on: the list
// says what to put back), removing (being taken off; finished at start).
struct Journal {
  std::string state, version;
  std::vector<std::pair<bool, std::string>> files;  // existed in the game's own files, relative path
};

bool ReadJournal(const GameInfo& g, Journal* j) {
  std::ifstream f(JournalFile(g), std::ios::binary);
  if (!f) return false;
  std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("state = ", 0) == 0) j->state = line.substr(8);
    else if (line.rfind("version = ", 0) == 0) j->version = line.substr(10);
    else if (line.rfind("file = ", 0) == 0 && line.size() > 9 && line[8] == '|')
      j->files.push_back({line[7] == '1', line.substr(9)});
  }
  return !j->state.empty();
}

bool WriteJournal(const GameInfo& g, const Journal& j) {
  std::string text = "# TRG Launcher: the title update's changes to the game's files. Do not edit.\n";
  text += "state = " + j.state + "\nversion = " + j.version + "\n";
  for (const auto& [existed, rel] : j.files) text += std::string("file = ") + (existed ? "1" : "0") + "|" + rel + "\n";
  return WriteTextAtomic(JournalFile(g), text);
}

// Puts the game's own files back from the journal and title-update.original. Safe to run again after an
// interruption: a file whose original is no longer in title-update.original was put back already.
std::string RestoreOriginals(const GameInfo& g, const Journal& j) {
  const fs::path game = PathOf(GameDataDir(g)), original = OriginalDir(g);
  std::error_code ec;
  fs::remove(Marker(g), ec);
  std::string error;
  for (const auto& [existed, rel] : j.files) {
    const fs::path target = game / fs::u8path(rel), kept = original / fs::u8path(rel);
    std::error_code e;
    if (existed) {
      if (!fs::exists(kept, e)) continue;
      fs::remove(target, e);
      fs::create_directories(target.parent_path(), e);
      fs::rename(kept, target, e);
      if (e && error.empty()) error = "Could not put back " + rel + ": " + e.message();
    } else {
      fs::remove(target, e);
    }
  }
  if (!error.empty()) return error;  // the journal stays, so the next start tries again
  fs::remove_all(original, ec);
  fs::remove(JournalFile(g), ec);
  return {};
}

std::string WriteMarker(const GameInfo& g, const std::string& version) {
  std::string text = "# TRG Launcher: the title update is on these files.\n";
  text += "version = " + Quote(version) + "\n";
  if (g.title_update.name) text += "name = " + Quote(g.title_update.name) + "\n";
  return WriteTextAtomic(Marker(g), text) ? std::string() : "Could not write " + Utf8(Marker(g));
}

// Puts the kept copy over the game's files.
std::string ApplyOverlay(trg::Task& task, const GameInfo& g, const std::string& version) {
  const fs::path kept = KeptDir(g), game = PathOf(GameDataDir(g)), original = OriginalDir(g);
  const std::vector<std::string> files = ListFiles(kept);
  if (files.empty()) return "The kept title update has no files.";
  Journal old;
  if (ReadJournal(g, &old)) return "The title update that is on now has to come off first.";
  Journal j;
  j.state = "applying";
  j.version = version;
  for (const std::string& rel : files) j.files.push_back({Exists(game / fs::u8path(rel)), rel});
  std::error_code ec;
  fs::remove_all(original, ec);
  if (!WriteJournal(g, j)) return "Could not write the title update's list of changes.";
  long long total = 0, done = 0;
  for (const std::string& rel : files) total += static_cast<long long>(fs::file_size(kept / fs::u8path(rel), ec));
  auto undo = [&](std::string why) {
    const std::string err = RestoreOriginals(g, j);
    return err.empty() ? why : why + " Putting the game's files back also failed (" + err +
                                       "); the launcher tries again when it starts.";
  };
  for (const auto& [existed, rel] : j.files) {
    if (task.cancelled()) return undo("Cancelled.");
    const fs::path target = game / fs::u8path(rel);
    if (existed) {
      const fs::path keep = original / fs::u8path(rel);
      std::error_code e;
      fs::create_directories(keep.parent_path(), e);
      fs::rename(target, keep, e);
      if (e) return undo("Could not set aside " + rel + ": " + e.message() + ".");
    }
    const std::string err = CopyOneFile(kept / fs::u8path(rel), target);
    if (!err.empty()) return undo(err + ".");
    done += static_cast<long long>(fs::file_size(kept / fs::u8path(rel), ec));
    task.Progress(done, total);
  }
  j.state = "applied";
  if (!WriteJournal(g, j)) return undo("Could not write the title update's list of changes.");
  return WriteMarker(g, version);
}

// Takes the update off the game's files (nothing when it is not on).
std::string TakeOff(const GameInfo& g) {
  Journal j;
  if (!ReadJournal(g, &j)) {
    std::error_code ec;
    fs::remove(Marker(g), ec);
    return {};
  }
  j.state = "removing";
  if (!WriteJournal(g, j)) return "Could not write the title update's list of changes.";
  return RestoreOriginals(g, j);
}

std::string FileName(const std::string& utf8_path) { return Utf8(PathOf(utf8_path).filename()); }

bool Contains(const std::string& haystack, const std::string& needle) {
  return !needle.empty() && Lower(haystack).find(Lower(needle)) != std::string::npos;
}

const DlcInfo* MatchDlc(const GameInfo& g, const AddonSource& s) {
  return MatchDlcPackage(g, s.path, s.info.display_name);
}

}  // namespace

const DlcInfo* MatchDlcPackage(const GameInfo& g, const std::string& utf8_path, const std::string& display_name) {
  const std::string file = Lower(FileName(utf8_path));
  for (const DlcInfo& d : g.dlc)
    if (d.file_name && Lower(d.file_name) == file) return &d;
  for (const DlcInfo& d : g.dlc)
    if (Contains(display_name, d.match ? d.match : d.name)) return &d;
  return nullptr;
}

// ------------------------------------------------------------- reading -----
PackageInfo ReadPackageInfo(const std::string& utf8_file) {
  PackageInfo info;
  std::ifstream f(PathOf(utf8_file), std::ios::binary);
  std::array<uint8_t, 0x1000> h{};
  if (!f.read(reinterpret_cast<char*>(h.data()), h.size())) return info;
  const bool magic = (h[0] == 'L' && h[1] == 'I' && h[2] == 'V' && h[3] == 'E') ||
                     (h[0] == 'P' && h[1] == 'I' && h[2] == 'R' && h[3] == 'S') ||
                     (h[0] == 'C' && h[1] == 'O' && h[2] == 'N' && h[3] == ' ');
  if (!magic) return info;
  info.ok = true;
  info.content_type = Be32(&h[0x344]);
  info.version = Be32(&h[0x358]);
  info.base_version = Be32(&h[0x35C]);
  info.title_id = Be32(&h[0x360]);
  for (size_t slot = 0; slot < 18 && info.display_name.empty(); ++slot) {
    const size_t base = 0x411 + slot * 0x80;
    for (size_t i = 0; i < 0x80; i += 2) {
      const uint16_t c = uint16_t((h[base + i] << 8) | h[base + i + 1]);
      if (c == 0) break;
      if (c < 0x80) {
        info.display_name += char(c);
      } else if (c < 0x800) {
        info.display_name += char(0xC0 | (c >> 6));
        info.display_name += char(0x80 | (c & 0x3F));
      } else {
        info.display_name += char(0xE0 | (c >> 12));
        info.display_name += char(0x80 | ((c >> 6) & 0x3F));
        info.display_name += char(0x80 | (c & 0x3F));
      }
    }
  }
  return info;
}

XexInfo ReadXexInfo(const std::string& utf8_file) {
  XexInfo x;
  std::ifstream f(PathOf(utf8_file), std::ios::binary);
  std::vector<uint8_t> h(0x10000);
  f.read(reinterpret_cast<char*>(h.data()), std::streamsize(h.size()));
  const size_t got = size_t(f.gcount());
  if (got < 0x18 || h[0] != 'X' || h[1] != 'E' || h[2] != 'X' || h[3] != '2') return x;
  const uint32_t count = Be32(&h[0x14]);
  bool patch = false;
  uint32_t patch_target = 0, patch_source = 0;
  for (uint32_t i = 0; i < count && 0x20 + size_t(i) * 8 <= got; ++i) {
    const uint8_t* e = &h[0x18 + size_t(i) * 8];
    const uint32_t key = Be32(e), at = Be32(e + 4);
    if (key == 0x000005FF && size_t(at) + 12 <= got) {
      // A title update's delta patch descriptor: its size, the version it makes and the version it patches. Some
      // patches (Outpost Kaloki X's Title Update 2) carry no execution info, only this.
      patch = true;
      patch_target = Be32(&h[at + 4]);
      patch_source = Be32(&h[at + 8]);
      continue;
    }
    if (key != 0x00040006) continue;  // execution info
    if (size_t(at) + 16 > got) return x;
    x.ok = true;
    x.media_id = Be32(&h[at]);
    x.version = Be32(&h[at + 4]);
    x.base_version = Be32(&h[at + 8]);
    x.title_id = Be32(&h[at + 12]);
  }
  if (patch) {  // the patch's own versions are what it brings default.xex from and to
    x.ok = true;
    x.version = patch_target;
    x.base_version = patch_source;
  }
  return x;
}

std::string VersionString(uint32_t v) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%u.%u.%u.%u", (v >> 28) & 0xF, (v >> 24) & 0xF, (v >> 8) & 0xFFFF, v & 0xFF);
  return buf;
}

std::vector<AddonSource> FindAddonSources(const std::string& utf8_path, uint32_t title_id, uint32_t content_type,
                                          uint32_t* other_title) {
  std::vector<AddonSource> out;
  if (other_title) *other_title = 0;
  auto wanted = [&](uint32_t type) {
    if (type != kContentTitleUpdate && type != kContentMarketplace) return false;
    return content_type == 0 || type == content_type;
  };
  auto add = [&](AddonSource s) {
    if (!wanted(s.info.content_type)) return;
    if (s.info.title_id != title_id) {
      if (other_title && *other_title == 0) *other_title = s.info.title_id;
      return;
    }
    for (const AddonSource& o : out)
      if (o.path == s.path) return;
    out.push_back(std::move(s));
  };
  auto package = [&](const fs::path& p) {
    PackageInfo info = ReadPackageInfo(Utf8(p));
    if (info.ok) add({Utf8(p), false, info});
  };
  auto extracted = [&](const fs::path& xexp) {
    const XexInfo x = ReadXexInfo(Utf8(xexp));
    if (!x.ok) return;
    AddonSource s{Utf8(xexp.parent_path()), true, {}};
    s.info.ok = true;
    s.info.content_type = kContentTitleUpdate;
    s.info.title_id = x.title_id ? x.title_id : title_id;  // a bare delta patch names no title
    s.info.version = x.version;
    s.info.base_version = x.base_version;
    s.info.display_name = Utf8(xexp.parent_path().filename());
    add(std::move(s));
  };
  std::error_code ec;
  const fs::path path = PathOf(utf8_path);
  if (fs::is_regular_file(path, ec)) {
    if (Lower(Utf8(path.extension())) == ".xexp")
      extracted(path);
    else
      package(path);
    return out;
  }
  if (!fs::is_directory(path, ec)) return out;
  int looked = 0;
  fs::recursive_directory_iterator it(path, fs::directory_options::skip_permission_denied, ec), end;
  for (; !ec && it != end && looked < 20000; it.increment(ec)) {
    if (it.depth() > 4) {
      it.disable_recursion_pending();
      continue;
    }
    std::error_code ec2;
    if (!it->is_regular_file(ec2)) continue;
    ++looked;
    const fs::path& p = it->path();
    if (Lower(Utf8(p.extension())) == ".xexp")
      extracted(p);
    else if (it->file_size(ec2) >= 0xA000)
      package(p);
  }
  return out;
}

// --------------------------------------------------------------- state -----
std::string AddonsDir(const GameInfo& game) { return GameDir(game) + "/addons"; }
std::string DlcDir(const GameInfo& game, const DlcInfo& dlc) { return AddonsDir(game) + "/dlc/" + dlc.id; }
std::string AddonsManifestPath(const GameInfo& game) { return GameDir(game) + "/addons.toml"; }

bool HasTitleUpdateStep(const GameInfo& game) { return game.title_update.name != nullptr; }
bool HasAddonSteps(const GameInfo& game) { return HasTitleUpdateStep(game) || !game.dlc.empty(); }

bool TitleUpdateInstalled(const GameInfo& game, std::string* version) {
  KeyValues kv;
  if (!ReadKeyValues(Marker(game), &kv)) return false;
  if (version) *version = kv.Get("version");
  return true;
}

bool TitleUpdateKept(const GameInfo& game) { return Exists(KeptInfo(game)) && Exists(KeptDir(game)); }

bool DlcInstalled(const GameInfo& game, const DlcInfo& dlc) {
  return Exists(DlcMarker(game, dlc)) && Exists(PathOf(DlcDir(game, dlc)));
}

int DlcInstalledCount(const GameInfo& game) {
  int n = 0;
  for (const DlcInfo& d : game.dlc) n += DlcInstalled(game, d) ? 1 : 0;
  return n;
}

bool RequiredAddonsMissing(const GameInfo& game) {
  if (HasTitleUpdateStep(game) && game.title_update.required) {
    std::string version;
    if (!TitleUpdateInstalled(game, &version)) return true;
    if (game.title_update.version && !version.empty() && version != game.title_update.version) return true;
  }
  for (const DlcInfo& d : game.dlc)
    if (d.required && !DlcInstalled(game, d)) return true;
  return false;
}

// ---------------------------------------------------------------- jobs -----
std::string InstallTitleUpdate(trg::Task& task, const GameInfo& game, const std::string& utf8_path) {
  const char* name = game.title_update.name ? game.title_update.name : "the title update";
  std::error_code ec;
  if (!Exists(PathOf(GameDataDir(game) + "/default.xex")))
    return std::string("Install ") + game.title + " first: the title update goes over its files.";
  task.SetLabel("Looking at your title update");
  uint32_t other = 0;
  std::vector<AddonSource> found = FindAddonSources(utf8_path, game.title_id, kContentTitleUpdate, &other);
  if (found.empty()) {
    if (other) {
      char buf[160];
      std::snprintf(buf, sizeof buf, "That is a title update for another game (title ID %08X), not %s.", other,
                    game.title);
      return buf;
    }
    return std::string("No title update for ") + game.title +
           " was found there. Choose the update's package (in its 000B0000 folder), the folder holding it, or a "
           "folder it was extracted to.";
  }
  // The one the port needs, when there are several.
  const AddonSource* pick = &found.front();
  if (game.title_update.version)
    for (const AddonSource& s : found)
      if (VersionString(s.info.version) == game.title_update.version) pick = &s;

  // Extract (or copy) it beside the kept copy first.
  const fs::path staging = StagingDir(game);
  fs::remove_all(staging, ec);
  fs::create_directories(staging, ec);
  task.SetLabel(std::string("Copying ") + name);
  std::string err;
  if (pick->extracted) {
    err = CopyFolder(task, PathOf(pick->path), staging);
  } else {
    stfs::StfsPackage pkg;
    if (!pkg.Open(PathOf(pick->path), &err)) {
      err = "The title update could not be read: " + err;
    } else if (!pkg.ExtractAll(staging, false,
                               [&task](const stfs::StfsEntry&, uint64_t done, uint64_t total) {
                                 task.Progress(static_cast<long long>(done), static_cast<long long>(total));
                                 return !task.cancelled();
                               },
                               &err)) {
      err = task.cancelled() ? "Cancelled." : "The title update could not be extracted: " + err;
    }
  }
  auto fail = [&](std::string why) {
    std::error_code e;
    fs::remove_all(staging, e);
    return why;
  };
  if (!err.empty()) return fail(err);
  const std::vector<std::string> files = ListFiles(staging);
  if (files.empty()) return fail("The title update has no files in it.");

  // Its version: the patch's own (default.xexp), else the package header's.
  uint32_t version = pick->info.version;
  for (const std::string& rel : files) {
    if (Lower(Utf8(fs::u8path(rel).extension())) != ".xexp") continue;
    const XexInfo x = ReadXexInfo(Utf8(staging / fs::u8path(rel)));
    if (!x.ok) continue;
    if (x.title_id != 0 && x.title_id != game.title_id) return fail("That title update is for another game.");
    version = x.version;
    break;
  }
  const std::string got = VersionString(version);
  if (game.title_update.version && got != game.title_update.version) {
    return fail("That is the update to version " + got + ". " + game.title + " needs " + name + " (version " +
                game.title_update.version + ").");
  }

  // Take off what is on now, keep the new copy, then put it on.
  err = TakeOff(game);
  if (!err.empty()) return fail("The title update that is on now could not be taken off: " + err);
  fs::remove(KeptInfo(game), ec);
  fs::remove_all(KeptDir(game), ec);
  fs::rename(staging, KeptDir(game), ec);
  if (ec) return fail("The title update could not be kept: " + ec.message());
  std::string info = "# TRG Launcher: the kept title update (title-update/), put back over a reinstalled game.\n";
  info += "version = " + Quote(got) + "\nsource = " + Quote(FileName(pick->path)) + "\n";
  info += "display_name = " + Quote(pick->info.display_name) + "\n";
  if (!WriteTextAtomic(KeptInfo(game), info)) return "Could not write " + Utf8(KeptInfo(game));
  task.SetLabel(std::string("Putting ") + name + " on the game's files");
  err = ApplyOverlay(task, game, got);
  WriteAddonsManifest(game);
  return err;
}

std::string RemoveTitleUpdate(trg::Task& task, const GameInfo& game, bool keep_copy) {
  task.SetLabel("Putting the game's own files back");
  const std::string err = TakeOff(game);
  if (err.empty() && !keep_copy) {
    std::error_code ec;
    fs::remove(KeptInfo(game), ec);
    fs::remove_all(KeptDir(game), ec);
  }
  WriteAddonsManifest(game);
  return err;
}

void ForgetTitleUpdateChanges(const GameInfo& game) {
  std::error_code ec;
  fs::remove(Marker(game), ec);
  fs::remove(JournalFile(game), ec);
  fs::remove_all(OriginalDir(game), ec);
}

std::string ReapplyTitleUpdate(trg::Task& task, const GameInfo& game) {
  if (!TitleUpdateKept(game) || !Exists(PathOf(GameDataDir(game) + "/default.xex"))) return {};
  ForgetTitleUpdateChanges(game);  // the game's files are new: the old list no longer holds
  KeyValues kv;
  ReadKeyValues(KeptInfo(game), &kv);
  task.SetLabel(std::string("Putting ") + (game.title_update.name ? game.title_update.name : "the title update") +
                " back on");
  const std::string err = ApplyOverlay(task, game, kv.Get("version"));
  WriteAddonsManifest(game);
  return err;
}

std::string InstallDlc(trg::Task& task, const GameInfo& game, const std::string& utf8_path,
                       std::vector<std::string>* installed) {
  task.SetLabel("Looking for downloadable content");
  uint32_t other = 0;
  const std::vector<AddonSource> found = FindAddonSources(utf8_path, game.title_id, kContentMarketplace, &other);
  struct Item {
    const AddonSource* source;
    const DlcInfo* dlc;
  };
  std::vector<Item> items;
  std::vector<std::string> unknown;
  for (const AddonSource& s : found) {
    if (s.extracted) continue;
    const DlcInfo* d = MatchDlc(game, s);
    bool dup = false;
    for (const Item& i : items) dup = dup || i.dlc == d;
    if (d && !dup)
      items.push_back({&s, d});
    else if (!d)
      unknown.push_back(s.info.display_name.empty() ? FileName(s.path) : s.info.display_name);
  }
  if (items.empty()) {
    if (!unknown.empty()) {
      std::string list;
      for (const std::string& u : unknown) list += (list.empty() ? "" : ", ") + u;
      return "That is downloadable content this port does not use (" + list + ").";
    }
    if (other) {
      char buf[160];
      std::snprintf(buf, sizeof buf, "That is downloadable content for another game (title ID %08X), not %s.", other,
                    game.title);
      return buf;
    }
    return std::string("No downloadable content for ") + game.title +
           " was found there. Choose a DLC package (in its 00000002 folder) or the folder holding them.";
  }
  // Extract each beside its folder, then swap it in.
  std::vector<std::unique_ptr<stfs::StfsPackage>> packages;
  long long total = 0, before = 0;
  for (size_t i = 0; i < items.size(); ++i) {
    std::string err;
    packages.push_back(std::make_unique<stfs::StfsPackage>());
    if (!packages[i]->Open(PathOf(items[i].source->path), &err))
      return std::string(items[i].dlc->name) + " could not be read: " + err;
    total += static_cast<long long>(packages[i]->total_file_bytes());
  }
  std::error_code ec;
  for (size_t i = 0; i < items.size(); ++i) {
    const DlcInfo& d = *items[i].dlc;
    task.SetLabel(std::string("Copying ") + d.name);
    const fs::path dir = PathOf(DlcDir(game, d));
    fs::path part = dir;
    part += ".part";
    fs::remove_all(part, ec);
    fs::create_directories(part, ec);
    std::string err;
    const bool ok = packages[i]->ExtractAll(part, false,
                                           [&task, before, total](const stfs::StfsEntry&, uint64_t done, uint64_t) {
                                             task.Progress(before + static_cast<long long>(done), total);
                                             return !task.cancelled();
                                           },
                                           &err);
    if (!ok || ListFiles(part).empty()) {
      fs::remove_all(part, ec);
      WriteAddonsManifest(game);
      if (task.cancelled()) return "Cancelled.";
      return std::string(d.name) + " could not be extracted: " + (err.empty() ? "it has no files" : err);
    }
    before += static_cast<long long>(packages[i]->total_file_bytes());
    fs::remove(DlcMarker(game, d), ec);
    fs::remove_all(dir, ec);
    fs::rename(part, dir, ec);
    if (ec) {
      fs::remove_all(part, ec);
      WriteAddonsManifest(game);
      return std::string(d.name) + " could not be put in place: " + ec.message();
    }
    char mask[16];
    std::snprintf(mask, sizeof mask, "0x%08X", packages[i]->license_mask());
    std::string text = "# TRG Launcher: this DLC is installed (its files are in the folder beside this file).\n";
    text += "name = " + Quote(d.name) + "\npackage = " + Quote(FileName(items[i].source->path)) + "\n";
    text += "display_name = " + Quote(items[i].source->info.display_name) + "\n";
    text += "version = " + Quote(VersionString(items[i].source->info.version)) + "\n";
    text += std::string("license_mask = ") + mask + "\n";
    if (!WriteTextAtomic(DlcMarker(game, d), text)) return "Could not write " + Utf8(DlcMarker(game, d));
    if (installed) installed->push_back(d.name);
  }
  WriteAddonsManifest(game);
  return {};
}

std::string RemoveDlc(trg::Task& task, const GameInfo& game, const DlcInfo& dlc) {
  task.SetLabel(std::string("Removing ") + dlc.name);
  std::error_code ec;
  fs::remove(DlcMarker(game, dlc), ec);  // first: a half removed folder is never taken for an installed one
  fs::remove_all(PathOf(DlcDir(game, dlc)), ec);
  WriteAddonsManifest(game);
  return ec ? std::string(dlc.name) + " could not be removed completely: " + ec.message() : std::string();
}

std::string RecoverAddons(const GameInfo& game) {
  if (!HasAddonSteps(game) && !Exists(PathOf(AddonsDir(game)))) return {};
  std::error_code ec;
  std::string done;
  fs::remove_all(StagingDir(game), ec);
  // The title update's list: undo a change that was cut short, or finish taking it off.
  Journal j;
  if (ReadJournal(game, &j)) {
    if (!Exists(PathOf(GameDataDir(game) + "/default.xex"))) {
      fs::remove(JournalFile(game), ec);  // the game's files are gone: nothing to put back
      fs::remove_all(OriginalDir(game), ec);
    } else if (j.state == "applying" || j.state == "removing") {
      const std::string err = RestoreOriginals(game, j);
      done = err.empty() ? (j.state == "applying"
                                ? "The title update was interrupted last time, so the game's own files were put back."
                                : "The title update was taken off (it was interrupted last time).")
                         : "The game's files could not all be put back: " + err;
    } else if (j.state == "applied" && !Exists(Marker(game))) {
      WriteMarker(game, j.version);
    }
  }
  if (Exists(KeptDir(game)) && !Exists(KeptInfo(game))) fs::remove_all(KeptDir(game), ec);
  // DLC: half extracted folders, and folders whose marker was not written.
  const fs::path dlc_root = PathOf(AddonsDir(game) + "/dlc");
  std::vector<fs::path> stray;
  for (auto it = fs::directory_iterator(dlc_root, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
    std::error_code e;
    if (!it->is_directory(e)) continue;
    fs::path marker = it->path();
    marker += ".toml";
    if (Utf8(it->path().extension()) == ".part" || !fs::exists(marker, e)) stray.push_back(it->path());
  }
  for (const fs::path& p : stray) fs::remove_all(p, ec);
  if (HasAddonSteps(game) && Exists(PathOf(GameDir(game)))) WriteAddonsManifest(game);
  return done;
}

void WriteAddonsManifest(const GameInfo& game) {
  std::ostringstream t;
  t << "# Written by the launcher: the add-ons installed for " << game.title << ".\n"
    << "# Paths are relative to this file's folder. Read by the game (launcher2/game_side/shared/addons.cpp).\n\n";
  std::string version;
  const bool tu = TitleUpdateInstalled(game, &version);
  t << "[title_update]\ninstalled = " << (tu ? "true" : "false") << "\n";
  if (tu) {
    t << "version = " << Quote(version) << "\n";
    if (game.title_update.name) t << "name = " << Quote(game.title_update.name) << "\n";
  }
  for (const DlcInfo& d : game.dlc) {
    if (!DlcInstalled(game, d)) continue;
    KeyValues kv;
    ReadKeyValues(DlcMarker(game, d), &kv);
    t << "\n[[dlc]]\nid = " << Quote(d.id) << "\nname = " << Quote(d.name) << "\npath = "
      << Quote(std::string("addons/dlc/") + d.id) << "\npackage = " << Quote(kv.Get("package"))
      << "\ndisplay_name = " << Quote(kv.Get("display_name")) << "\nlicense_mask = "
      << (kv.Get("license_mask").empty() ? "0xFFFFFFFF" : kv.Get("license_mask")) << "\n";
  }
  WriteTextAtomic(PathOf(AddonsManifestPath(game)), t.str());
}

}  // namespace trg::hub
