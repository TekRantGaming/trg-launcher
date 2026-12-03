// Home in the single game layout (launcher3, design A "Spotlight"): the game's page is the whole launcher. The art
// fills the window with the logo and a status line on the left, then a row of buttons (Play, Settings, Saves and
// install, Add to Steam), a row of cards (Achievements, What's new, Shaders or Add-ons, Discord) and a strip of the
// other TekRantGaming projects along the bottom.
//
// Up and down move between the three rows, left and right along a row; A does the focused thing, Start plays, Y is
// Add to Steam, B asks before closing the launcher.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <trg/platform.h>

#include "addons.h"
#include "app.h"
#include "shaders.h"
#include "sounds.h"

namespace trg::hub {
namespace {

using namespace dash;

struct SingleHomeState {
  int row = 0;  // 0 buttons, 1 cards, 2 other projects
  int col[3] = {0, 0, 0};
};
SingleHomeState sh;

const char* kDot = "  \xC2\xB7  ";

std::string Percent(float f) {
  if (f < 0) return "";
  char b[16];
  std::snprintf(b, sizeof b, "  %.0f%%", double(f) * 100.0);
  return b;
}

std::string Thousands(long long n) {
  std::string s = std::to_string(n);
  for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
  return s;
}

// What the third card shows.
enum class Third { kShaders, kAddons, kSaves };
Third ThirdCard(const GameInfo& g) {
  if (g.prepares_shaders) return Third::kShaders;
  if (HasAddonSteps(g)) return Third::kAddons;
  return Third::kSaves;
}

void SmallAndBig(ImVec2 a, const std::string& small, const std::string& big, float big_size = 24) {
  const Frame& f = F();
  Text(f.regular, 13, ImVec2(a.x + 18 * f.s, a.y + 15 * f.s), White(0.62f), small);
  Text(f.semibold, big_size, ImVec2(a.x + 18 * f.s, a.y + 33 * f.s), White(), big);
}

void Check(ImVec2 c, float r, ImU32 col) {
  const Frame& f = F();
  f.dl->AddPolyline(std::vector<ImVec2>{ImVec2(c.x - r, c.y), ImVec2(c.x - r * 0.3f, c.y + r * 0.7f),
                                        ImVec2(c.x + r, c.y - r * 0.7f)}.data(),
                    3, col, ImDrawFlags_None, 2.6f * f.s);
}

void ShadersCard(App& app, const GameInfo& game, ImVec2 a, ImVec2 b) {
  const Frame& f = F();
  Card(a, b);
  trg::SettingsStore& ls = app.launcher_settings();
  const bool ready = ShadersReady(ls, game);
  const long long n = ShaderCount(ls, game);
  if (ready) {
    Check(ImVec2(a.x + 30 * f.s, a.y + 50 * f.s), 9 * f.s, IM_COL32(63, 209, 122, 255));
    Text(f.regular, 13, ImVec2(a.x + 18 * f.s, a.y + 15 * f.s), White(0.62f), "Shaders");
    Text(f.semibold, 24, ImVec2(a.x + 48 * f.s, a.y + 33 * f.s), White(), n > 0 ? Thousands(n) + " ready" : "Ready");
  } else {
    SmallAndBig(a, "Shaders", app.state(0) == GameState::kInstalled ? "Not prepared" : "After setup");
  }
  const std::string line = ready ? "Built for this version. No pauses for new effects."
                                 : "Built once before you play, so the game never pauses for a new effect.";
  Text(f.regular, 14, ImVec2(a.x + 18 * f.s, a.y + 74 * f.s), White(0.6f), line, (b.x - a.x) / f.s - 36);
}

void AddonsCard(const GameInfo& game, ImVec2 a, ImVec2 b) {
  const Frame& f = F();
  Card(a, b);
  std::string big, line;
  std::string version;
  const bool tu = HasTitleUpdateStep(game) && TitleUpdateInstalled(game, &version);
  if (HasTitleUpdateStep(game)) big = tu ? std::string(game.title_update.name) : "Title update needed";
  if (!game.dlc.empty()) {
    const std::string dlc = std::to_string(DlcInstalledCount(game)) + " of " + std::to_string(game.dlc.size()) + " DLC";
    if (big.empty())
      big = dlc;
    else
      line = dlc + " installed";
  }
  if (tu && !version.empty()) line = "Version " + version + (line.empty() ? "" : kDot + line);
  SmallAndBig(a, "Add-ons", big, 22);
  Text(f.regular, 14, ImVec2(a.x + 18 * f.s, a.y + 74 * f.s), White(0.6f),
       line.empty() ? std::string("From your own console.") : line, (b.x - a.x) / f.s - 36);
}

void DiscordCard(App& app, ImVec2 a, ImVec2 b) {
  const Frame& f = F();
  f.dl->AddRectFilled(a, b, IM_COL32(76, 88, 228, 230), 10 * f.s);
  if (Hover(a, b)) f.dl->AddRectFilled(a, b, White(0.06f), 10 * f.s);
  Text(f.regular, 13, ImVec2(a.x + 18 * f.s, a.y + 15 * f.s), IM_COL32(223, 227, 255, 255), "Community");
  float x = a.x + 18 * f.s;
  if (const Texture& mark = app.discord_icon()) {
    const float m = 26 * f.s;
    f.dl->AddImage(ImTextureRef(mark.id), ImVec2(x, a.y + 36 * f.s), ImVec2(x + m, a.y + 36 * f.s + m));
    x += m + 10 * f.s;
  }
  Text(f.semibold, 20, ImVec2(x, a.y + 37 * f.s), White(), "Join our Discord");
  Text(f.regular, 14, ImVec2(a.x + 18 * f.s, a.y + 74 * f.s), IM_COL32(223, 227, 255, 230),
       "Bug reports, news and test builds", (b.x - a.x) / f.s - 36);
}

// A soft backdrop in the game's colour, until (or when there is no) art.
void AccentBackdrop(const ImVec4& accent) {
  const Frame& f = F();
  const ImU32 deep = IM_COL32(int(accent.x * 60), int(accent.y * 60), int(accent.z * 60), 255);
  f.dl->AddRectFilledMultiColor(f.o, f.end, IM_COL32(8, 9, 12, 255), deep, deep, IM_COL32(8, 9, 12, 255));
  const ImVec2 c(f.X(900), f.Y(300));
  for (int i = 12; i > 0; --i)
    f.dl->AddCircleFilled(c, float(i) * 26 * f.s, Accent(accent, 0.018f), 64);
}

// The game's state, in one line, with a dot: green when it can be played.
void StatusLine(App& app, int g, float y) {
  const Frame& f = F();
  const GameInfo& game = Games()[g];
  GameUi& gu = app.game_ui(g);
  const float x = f.X(50);
  if (gu.jobs.task.running()) {
    const float fr = gu.jobs.task.fraction();
    Text(f.regular, 16, ImVec2(x, y), White(0.9f), gu.jobs.task.label() + Percent(fr));
    Bar(ImVec2(x, y + 28 * f.s), ImVec2(x + 440 * f.s, y + 34 * f.s), fr, White());
    return;
  }
  if (gu.jobs.message_is_error && !gu.jobs.message.empty()) {
    Text(f.regular, 15, ImVec2(x, y), IM_COL32(255, 130, 120, 255), gu.jobs.message, 760);
    return;
  }
  const std::string v = InstalledVersion(game);
  std::string line;
  ImU32 dot = IM_COL32(242, 198, 109, 255);
  switch (app.state(g)) {
    case GameState::kNotDownloaded: line = "Not on this PC yet" + std::string(kDot) + "Download gets the newest version"; break;
    case GameState::kDownloaded:
      if (!BaseInstalled(game))
        line = (v.empty() ? std::string("Downloaded") : "Version " + v) + kDot + "Set up asks for your " +
               (game.source == InstallSource::kDisc ? "disc image" : "copy of the game");
      else
        line = (v.empty() ? std::string("Installed") : "Version " + v) + kDot +
               (HasTitleUpdateStep(game) && !TitleUpdateInstalled(game)
                    ? std::string(game.title_update.name) + " needed"
                    : std::string("Add-ons needed"));
      break;
    case GameState::kInstalled: {
      dot = IM_COL32(63, 209, 122, 255);
      line = app.running_game() == g ? "Playing now" : "Ready to play";
      if (!v.empty()) line += kDot + ("Version " + v);
      std::string tu;
      if (HasTitleUpdateStep(game) && TitleUpdateInstalled(game, &tu)) line += kDot + std::string(game.title_update.name);
      if (game.prepares_shaders)
        line += kDot + std::string(ShadersReady(app.launcher_settings(), game) ? "Shaders ready" : "Shaders not prepared");
      GameAchievements& ach = app.achievements(g);
      if (ach.list_found && !ach.cards.empty())
        line += kDot + std::to_string(ach.unlocked) + " of " + std::to_string(ach.cards.size()) + " achievements";
      if (!gu.jobs.update_found.empty()) line += kDot + ("Version " + gu.jobs.update_found + " is out");
      break;
    }
  }
  f.dl->AddCircleFilled(ImVec2(x + 5 * f.s, y + 10 * f.s), 8 * f.s, (dot & 0x00FFFFFF) | 0x30000000);
  f.dl->AddCircleFilled(ImVec2(x + 5 * f.s, y + 10 * f.s), 4.5f * f.s, dot);
  Text(f.regular, 16, ImVec2(x + 1 + 20 * f.s, y + 1.5f * f.s), Black(0.5f), line);
  Text(f.regular, 16, ImVec2(x + 20 * f.s, y), White(0.9f), line);
}

}  // namespace

void FocusSingleHomePlay() { sh = SingleHomeState(); }

void DrawSingleHome(App& app) {
  const Frame& f = F();
  const int g = 0;
  const GameInfo& game = Games()[g];
  const ProjectConfig& p = Project();
  Projects& projects = app.projects();

  // What each row holds.
  std::vector<int> buttons = {0, 1, 2};  // Play, Settings, Saves and install, (Add to Steam)
  if (!p.steam_art_base.empty()) buttons.push_back(3);
  std::vector<int> cards = {0, 1, 2};  // Achievements, What's new, third card, (Discord)
  if (!p.discord_url.empty()) cards.push_back(3);
  const int tiles_n = int(projects.list().size());
  const int counts[3] = {int(buttons.size()), int(cards.size()), tiles_n};

  // Input.
  if (Pressed(Btn::kB)) {
    sound::Play(sound::Sound::kBack);
    Confirm("Close the launcher?", "You can open it again from your desktop or Steam.", "Close", [&app] { app.Quit(); });
  }
  if (Pressed(Btn::kUp) && sh.row > 0) --sh.row;
  if (Pressed(Btn::kDown) && sh.row < 2 && counts[sh.row + 1] > 0) ++sh.row;
  if (Pressed(Btn::kLeft)) sh.col[sh.row] = std::max(0, sh.col[sh.row] - 1);
  if (Pressed(Btn::kRight)) sh.col[sh.row] = std::min(counts[sh.row] - 1, sh.col[sh.row] + 1);
  for (int r = 0; r < 3; ++r) sh.col[r] = std::clamp(sh.col[r], 0, std::max(0, counts[r] - 1));

  // Art.
  f.dl->AddRectFilled(f.o, f.end, IM_COL32(8, 8, 10, 255));
  const Texture& hero = app.art().Get(g, ArtKind::kHero);
  if (hero)
    Backdrop(hero, 1.0f, 0.72f);
  else
    AccentBackdrop(game.accent);
  Shade();
  f.dl->AddRectFilledMultiColor(f.o, ImVec2(f.end.x, f.Y(120)), Black(0.6f), Black(0.6f), Black(0.0f), Black(0.0f));
  // The cards and strip sit on a darker floor so they read over any art.
  f.dl->AddRectFilledMultiColor(ImVec2(f.o.x, f.Y(380)), f.end, Black(0.0f), Black(0.0f), Black(0.7f), Black(0.7f));

  // Brand, top left; the clock and the settings button, top right.
  {
    const float y = f.Y(22);
    const ImVec2 t = TextSize(f.bold, 13, "TRG");
    const ImVec2 ca(f.X(48), y), cb(ca.x + t.x + 14 * f.s, y + t.y + 6 * f.s);
    f.dl->AddRectFilled(ca, cb, IM_COL32(63, 209, 122, 255), 4 * f.s);
    Text(f.bold, 13, ImVec2(ca.x + 7 * f.s, ca.y + 3 * f.s), IM_COL32(4, 20, 11, 255), "TRG");
    Text(f.semibold, 13, ImVec2(cb.x + 10 * f.s, ca.y + 3 * f.s), White(0.7f), "TEKRANTGAMING LAUNCHER");
  }
  if (TopBar({}, true)) app.OpenCollection();

  // Logo.
  float y = f.Y(78);
  const Texture& logo = app.art().Get(g, ArtKind::kLogo);
  if (logo) {
    float w = 420 * f.s, h = w * float(logo.height) / float(logo.width);
    if (h > 190 * f.s) {
      h = 190 * f.s;
      w = h * float(logo.width) / float(logo.height);
    }
    f.dl->AddImage(ImTextureRef(logo.id), ImVec2(f.X(48), y + (190 * f.s - h)), ImVec2(f.X(48) + w, y + 190 * f.s));
  } else {
    Text(f.bold, 58, ImVec2(f.X(48), y + 90 * f.s), White(), game.title);
    if (game.tagline) Text(f.regular, 17, ImVec2(f.X(50), y + 160 * f.s), White(0.75f), game.tagline);
  }
  StatusLine(app, g, f.Y(290));

  // Buttons.
  int clicked_row = -1, clicked_col = -1, hovered_row = -1, hovered_col = -1;
  {
    const std::string primary = app.PrimaryLabel(g);
    const std::string labels[4] = {primary, "Settings", "Saves and install", app.SteamLabel()};
    float x = f.X(48);
    const float by = f.Y(330);
    for (int i = 0; i < counts[0]; ++i) {
      const int which = buttons[size_t(i)];
      const bool focused = sh.row == 0 && sh.col[0] == i;
      const PillRect r = Pill(ImVec2(x, by), labels[which], which == 0, focused, which == 0 && primary == "Play", 52);
      if (Hover(r.a, r.b)) hovered_row = 0, hovered_col = i;
      if (Clicked(r.a, r.b)) clicked_row = 0, clicked_col = i;
      x = r.b.x + 14 * f.s;
    }
  }

  // Cards.
  {
    const float top = f.Y(412), bottom = f.Y(530);
    const float weights[4] = {1.25f, 1.25f, 1.05f, 1.0f};
    float sum = 0;
    for (int i = 0; i < counts[1]; ++i) sum += weights[cards[size_t(i)]];
    const float gap = 14 * f.s, total = f.size.x - 96 * f.s - gap * float(counts[1] - 1);
    float x = f.X(48);
    for (int i = 0; i < counts[1]; ++i) {
      const int which = cards[size_t(i)];
      const ImVec2 a(x, top), b(x + total * weights[which] / sum, bottom);
      switch (which) {
        case 0: DrawAchievementsCard(app, g, a, b); break;
        case 1: DrawNewsCard(app, g, a, b); break;
        case 2:
          switch (ThirdCard(game)) {
            case Third::kShaders: ShadersCard(app, game, a, b); break;
            case Third::kAddons: AddonsCard(game, a, b); break;
            case Third::kSaves: DrawSavesCard(app, g, a, b); break;
          }
          break;
        case 3: DiscordCard(app, a, b); break;
      }
      if (sh.row == 1 && sh.col[1] == i) FocusRing(a, b, 10);
      if (Hover(a, b)) hovered_row = 1, hovered_col = i;
      if (Clicked(a, b)) clicked_row = 1, clicked_col = i;
      x = b.x + gap;
    }
  }

  // More from TekRantGaming.
  if (tiles_n > 0) {
    Text(f.semibold, 15, f.P(50, 548), White(0.9f), "More from TekRantGaming");
    const float th = 84 * f.s, tw = th * 1.96f, gap = 11 * f.s, ty = f.Y(574);
    // The strip scrolls so the focused tile stays in view.
    const int fit = std::max(1, int((f.size.x - 96 * f.s + gap) / (tw + gap)));
    const int first = std::clamp(sh.col[2] - fit + 1, 0, std::max(0, tiles_n - fit));
    for (int k = 0; k < fit && first + k < tiles_n; ++k) {
      const int i = first + k;
      const ImVec2 a(f.X(48) + float(k) * (tw + gap), ty), b(a.x + tw, ty + th);
      const ProjectInfo& info = projects.info(size_t(i));
      const OtherProject& op = projects.list()[size_t(i)];
      f.dl->AddRectFilled(ImVec2(a.x + 3 * f.s, a.y + 6 * f.s), ImVec2(b.x + 3 * f.s, b.y + 6 * f.s), Black(0.4f),
                          8 * f.s);
      if (info.grid) {
        FitArt(info.grid, a, b, 8 * f.s);
      } else {
        f.dl->AddRectFilled(a, b, White(0.1f), 8 * f.s);
        Text(f.semibold, 15, ImVec2(a.x + 12 * f.s, a.y + 12 * f.s), White(0.9f), op.name, tw / f.s - 24);
      }
      if (sh.row == 2 && sh.col[2] == i) FocusRing(a, b, 8);
      if (Hover(a, b)) hovered_row = 2, hovered_col = i;
      if (Clicked(a, b)) clicked_row = 2, clicked_col = i;
    }
  }

  if (hovered_row >= 0 && MouseMoved() && (sh.row != hovered_row || sh.col[hovered_row] != hovered_col)) {
    sh.row = hovered_row;
    sh.col[hovered_row] = hovered_col;
    sound::Play(sound::Sound::kMove);
  }

  // Actions.
  int row = clicked_row, col = clicked_col;
  if (Pressed(Btn::kA)) row = sh.row, col = sh.col[sh.row];
  if (Pressed(Btn::kStart)) row = 0, col = 0;
  if (Pressed(Btn::kY) && !p.steam_art_base.empty()) row = 0, col = 3;
  if (Pressed(Btn::kX) && app.game_ui(g).jobs.task.running() &&
      app.game_ui(g).jobs.kind != GameJobs::Kind::kInstall)
    app.game_ui(g).jobs.task.Cancel();
  if (row == 0 && col >= 0 && col < counts[0]) {
    switch (buttons[size_t(col)]) {
      case 0: app.PrimaryAction(g); break;
      case 1: app.OpenGameSettings(g); break;
      case 2: app.OpenGameSettings(g, "Saves and install"); break;
      case 3: app.SteamPressed(); break;
    }
  } else if (row == 1 && col >= 0 && col < counts[1]) {
    switch (cards[size_t(col)]) {
      case 0: app.OpenGameSettings(g, "Achievements"); break;
      case 1:
        trg::OpenUrl(p.news_url.empty() ? "https://github.com/" + p.repo + "/releases" : p.news_url);
        break;
      case 2:
        app.OpenGameSettings(g, ThirdCard(game) == Third::kShaders  ? "Shaders"
                                : ThirdCard(game) == Third::kAddons ? "Add-ons"
                                                                    : "Saves and install");
        break;
      case 3: app.OpenDiscord(); break;
    }
  } else if (row == 2 && col >= 0 && col < tiles_n) {
    FocusProject(col);
    app.OpenProjects();
  }

  std::vector<Hint> hints = {{Btn::kA, "Select"}};
  if (!p.steam_art_base.empty()) hints.push_back({Btn::kY, app.SteamLabel()});
  if (app.game_ui(g).jobs.task.running() && app.game_ui(g).jobs.kind == GameJobs::Kind::kDownload)
    hints.push_back({Btn::kX, "Cancel download"});
  hints.push_back({Btn::kB, "Close"});
  HintBar(hints);
}

}  // namespace trg::hub
