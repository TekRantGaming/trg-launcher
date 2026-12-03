// The add-ons the launcher installed (GameInfo::title_update, GameInfo::dlc; launcher2/src/addons.h), as the game
// sees them.
//
// The title update needs nothing here: the launcher puts its files over the game's own in games/<id>/game (the
// folder passed as --game_data_root), so the game simply finds the updated files, default.xexp included. A port
// whose code was recompiled from the updated executable can check AddonsList::title_update_version at start and
// refuse to run without the update it was built on.
//
// DLC is extracted to games/<id>/addons/dlc/<dlc id>/ and listed in games/<id>/addons.toml:
//
//   [title_update]
//   installed = true
//   version = "1.0.2.0"
//
//   [[dlc]]
//   id = "map_pack_1"
//   name = "Map Pack 1"
//   path = "addons/dlc/map_pack_1"     relative to addons.toml's folder (games/<id>)
//   package = "<the package's file name, its content ID>"
//   display_name = "<the name in the package's header>"
//   license_mask = 0xFFFFFFFF
//
// Hand each DLC folder to the runtime's content system the way the port needs: the usual one is to mount it where
// the game enumerates marketplace content (XContentCreateEnumerator for content type 0x00000002), with the package
// file name as the content's file name and license_mask as its license.

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace bk {

struct InstalledDlc {
  std::string id, name, display_name, package;
  std::filesystem::path folder;  // absolute
  uint32_t license_mask = 0xFFFFFFFF;
};

struct AddonsList {
  bool title_update = false;
  std::string title_update_version;
  std::vector<InstalledDlc> dlc;
};

namespace {

std::string Value(const std::string& line) {
  const size_t eq = line.find('=');
  if (eq == std::string::npos) return {};
  std::string v = line.substr(eq + 1);
  while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(0, 1);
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

std::string Key(const std::string& line) {
  const size_t eq = line.find('=');
  std::string k = eq == std::string::npos ? std::string() : line.substr(0, eq);
  while (!k.empty() && k.back() == ' ') k.pop_back();
  return k;
}

}  // namespace

// `game_data_root` is the folder the launcher passed (games/<id>/game); addons.toml is in the folder above it.
AddonsList ReadAddons(const std::filesystem::path& game_data_root) {
  AddonsList list;
  const std::filesystem::path base = game_data_root.parent_path();
  std::ifstream f(base / "addons.toml", std::ios::binary);
  std::string line, section;
  while (std::getline(f, line)) {
    if (line.rfind("[[dlc]]", 0) == 0) {
      section = "dlc";
      list.dlc.emplace_back();
      continue;
    }
    if (line.rfind("[", 0) == 0) {
      section = line.rfind("[title_update]", 0) == 0 ? "title_update" : "";
      continue;
    }
    const std::string key = Key(line), value = Value(line);
    if (key.empty()) continue;
    if (section == "title_update") {
      if (key == "installed") list.title_update = value == "true";
      if (key == "version") list.title_update_version = value;
    } else if (section == "dlc" && !list.dlc.empty()) {
      InstalledDlc& d = list.dlc.back();
      if (key == "id") d.id = value;
      else if (key == "name") d.name = value;
      else if (key == "display_name") d.display_name = value;
      else if (key == "package") d.package = value;
      else if (key == "path") d.folder = base / std::filesystem::u8path(value);
      else if (key == "license_mask") d.license_mask = uint32_t(std::strtoul(value.c_str(), nullptr, 0));
    }
  }
  return list;
}

}  // namespace bk
