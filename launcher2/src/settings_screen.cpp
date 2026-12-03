// Settings, as on the Xbox: sections down the left, the section's settings in
// the middle, and help for the focused setting on the right. Each game has its
// own (written to its own games/<id>/<id>.toml, which the game reads at start;
// keys starting with the project's setting_prefix are read by the game side
// hooks in launcher2/game_side). The launcher's own settings use the same screen.
//
// Up and down move, Right or A enters a section, Left or Right change a value,
// A toggles or opens, X puts a setting back, B goes back, LB and RB change
// section.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <trg/platform.h>

#include "addons.h"
#include "app.h"
#include "shaders.h"
#include "sounds.h"

namespace trg::hub {
namespace {

using namespace dash;

// A game side setting's name: the project's prefix and `name` ("bk_" + "frame_rate" for the Whopping
// collection). The strings live for the whole run, as the rows keep the pointer.
const char* K(const char* name) {
  static std::unordered_map<std::string, std::string> names;
  auto it = names.find(name);
  if (it == names.end()) it = names.emplace(name, Project().setting_prefix + name).first;
  return it->second.c_str();
}

struct Section {
  const char* name;
  std::function<void(Rows&)> draw;
};

// ------------------------------------------------------------- screen -----
// Returns true when B is pressed on the section list (leave the screen).
bool SettingsScreen(SettingsView& v, const std::vector<std::string>& crumbs, const std::vector<Section>& sections,
                    trg::SettingsStore* store, const Texture& blur) {
  const Frame& f = F();
  const int n = int(sections.size());
  v.section = std::clamp(v.section, 0, n - 1);

  bool leave = false;
  if (Pressed(Btn::kLB)) v.section = (v.section + n - 1) % n;
  if (Pressed(Btn::kRB)) v.section = (v.section + 1) % n;
  if (!v.in_rows) {
    if (Pressed(Btn::kUp)) v.section = std::max(0, v.section - 1);
    if (Pressed(Btn::kDown)) v.section = std::min(n - 1, v.section + 1);
    if (Pressed(Btn::kRight) || Pressed(Btn::kA)) {
      v.in_rows = v.rows[v.section].count > 0;
      Consume(Btn::kRight);  // the rows must not see the press that entered them
      Consume(Btn::kA);
    }
    if (Pressed(Btn::kB)) leave = true;
  } else if (Pressed(Btn::kB)) {
    v.in_rows = false;
    Consume(Btn::kB);
  }

  BlurBackdrop(blur);
  TopBar(crumbs);

  // Sections.
  // Sections 54 units apart, closer when there are many (the single game layout has up to 12), so the list always
  // ends above the hints.
  const float step = std::min(54.0f, (f.size.y / f.s - 96 - 64) / float(std::max(n, 1)));
  for (int i = 0; i < n; ++i) {
    const ImVec2 a(f.X(48), f.Y(96 + i * step)), b(f.X(48 + 280), f.Y(96 + i * step + step - 6));
    const bool sel = i == v.section;
    const bool hover = Hover(a, b);
    if (sel)
      f.dl->AddRectFilled(a, b, v.in_rows ? White(0.16f) : White(), 8 * f.s);
    else if (hover)
      f.dl->AddRectFilled(a, b, White(0.08f), 8 * f.s);
    const ImVec2 t = TextSize(sel && !v.in_rows ? f.semibold : f.regular, 17, sections[i].name);
    Text(sel && !v.in_rows ? f.semibold : f.regular, 17, ImVec2(a.x + 20 * f.s, a.y + (b.y - a.y - t.y) * 0.5f),
         sel && !v.in_rows ? IM_COL32(17, 17, 20, 255) : White(sel ? 1.0f : 0.72f), sections[i].name);
    if (hover && ImGui::IsMouseClicked(0)) {
      v.section = i;
      v.in_rows = false;
    }
  }

  // The section's rows.
  const float left = 372, right = 940;
  Text(f.semibold, 28, f.P(left + 24, 90), White(), sections[v.section].name);
  RowsState& rs = v.rows[v.section];
  std::string help_title, help_text;
  bool back_out = false;
  {
    Rows rows(rs, f.P(left, 146), ImVec2(f.X(right), f.B(70)), v.in_rows, store);
    sections[v.section].draw(rows);
    help_title = rows.help_title();
    help_text = rows.help_text();
    if (rows.mouse_took_focus()) v.in_rows = true;
    back_out = rows.left_unused();
  }
  if (back_out) v.in_rows = false;

  // Help for the focused row.
  if (v.in_rows && !help_text.empty() && !help_title.empty()) {
    const float hx = std::max(right + 32, 964.0f);
    const ImVec2 a(f.X(hx), f.Y(146));
    const float w = std::max(200.0f, (f.size.x / f.s) - hx - 48);
    const float th = TextSize(f.regular, 15, help_text, w - 36).y;
    const ImVec2 b(a.x + w * f.s, a.y + 64 * f.s + th);
    Card(a, b, 0.07f);
    Text(f.semibold, 16, ImVec2(a.x + 18 * f.s, a.y + 18 * f.s), White(), help_title, w - 36);
    Text(f.regular, 15, ImVec2(a.x + 18 * f.s, a.y + 46 * f.s), White(0.66f), help_text, w - 36);
  }

  if (v.in_rows)
    HintBar({{Btn::kA, "Change"}, {Btn::kX, "Default"}, {Btn::kB, "Back"}, {Btn::kLB, ""}, {Btn::kRB, "Section"}});
  else
    HintBar({{Btn::kA, "Select"}, {Btn::kB, "Back"}, {Btn::kLB, ""}, {Btn::kRB, "Section"}});
  return leave;
}

// --------------------------------------------------------------- keys ------
// ImGui keys -> the key names ReXGlue's keyboard settings use (ui/keybinds.cpp).
std::string KeyName(ImGuiKey k) {
  if (k >= ImGuiKey_A && k <= ImGuiKey_Z) return std::string(1, char('A' + (k - ImGuiKey_A)));
  if (k >= ImGuiKey_0 && k <= ImGuiKey_9) return std::string(1, char('0' + (k - ImGuiKey_0)));
  if (k >= ImGuiKey_F1 && k <= ImGuiKey_F12) return "F" + std::to_string(1 + (k - ImGuiKey_F1));
  if (k >= ImGuiKey_Keypad0 && k <= ImGuiKey_Keypad9) return "Numpad" + std::to_string(k - ImGuiKey_Keypad0);
  switch (k) {
    case ImGuiKey_GraveAccent: return "Backtick";
    case ImGuiKey_Minus: return "Minus";
    case ImGuiKey_Equal: return "Plus";
    case ImGuiKey_Comma: return "Comma";
    case ImGuiKey_Period: return "Period";
    case ImGuiKey_Semicolon: return "Semicolon";
    case ImGuiKey_Slash: return "Slash";
    case ImGuiKey_Backslash: return "Backslash";
    case ImGuiKey_LeftBracket: return "LBracket";
    case ImGuiKey_RightBracket: return "RBracket";
    case ImGuiKey_Apostrophe: return "Quote";
    case ImGuiKey_Enter: return "Return";
    case ImGuiKey_KeypadEnter: return "NumpadEnter";
    case ImGuiKey_Space: return "Space";
    case ImGuiKey_Tab: return "Tab";
    case ImGuiKey_Backspace: return "Backspace";
    case ImGuiKey_Delete: return "Delete";
    case ImGuiKey_Insert: return "Insert";
    case ImGuiKey_Home: return "Home";
    case ImGuiKey_End: return "End";
    case ImGuiKey_PageUp: return "PageUp";
    case ImGuiKey_PageDown: return "PageDown";
    case ImGuiKey_LeftArrow: return "Left";
    case ImGuiKey_RightArrow: return "Right";
    case ImGuiKey_UpArrow: return "Up";
    case ImGuiKey_DownArrow: return "Down";
    case ImGuiKey_KeypadAdd: return "NumpadPlus";
    case ImGuiKey_KeypadSubtract: return "NumpadMinus";
    case ImGuiKey_KeypadMultiply: return "NumpadStar";
    case ImGuiKey_KeypadDivide: return "NumpadSlash";
    case ImGuiKey_CapsLock: return "CapsLock";
    case ImGuiKey_MouseLeft: return "LMB";
    case ImGuiKey_MouseRight: return "RMB";
    case ImGuiKey_MouseMiddle: return "MMB";
    default: return "";
  }
}

// What the SDK binds by default (input/mnk/mnk_input_driver.cpp), so the
// screen shows the real keys before the player changes anything.
struct Bind {
  const char* key;
  const char* label;
  const char* def;
};
const Bind kBinds[] = {
    {"keybind_lstick_up", "Move forward", "W"},
    {"keybind_lstick_down", "Move back", "S"},
    {"keybind_lstick_left", "Move left", "A"},
    {"keybind_lstick_right", "Move right", "D"},
    {"keybind_rstick_up", "Look up", "Up"},
    {"keybind_rstick_down", "Look down", "Down"},
    {"keybind_rstick_left", "Look left", "Left"},
    {"keybind_rstick_right", "Look right", "Right"},
    {"keybind_a", "A button", "Semicolon,Space"},
    {"keybind_b", "B button", "Quote,Backspace"},
    {"keybind_x", "X button", "L"},
    {"keybind_y", "Y button", "P"},
    {"keybind_left_trigger", "Left trigger", "Q,I"},
    {"keybind_right_trigger", "Right trigger", "E,O"},
    {"keybind_left_shoulder", "Left bumper", "1"},
    {"keybind_right_shoulder", "Right bumper", "3"},
    {"keybind_lstick_press", "Left stick click", "F"},
    {"keybind_rstick_press", "Right stick click", "K"},
    {"keybind_dpad_up", "D pad up", "Shift+Up"},
    {"keybind_dpad_down", "D pad down", "Shift+Down"},
    {"keybind_dpad_left", "D pad left", "Shift+Left"},
    {"keybind_dpad_right", "D pad right", "Shift+Right"},
    {"keybind_start", "Start", "X,Return"},
    {"keybind_back", "Back", "Z,Tab"},
};

// Controller buttons for remapping (<prefix>remap_<button> = the button it acts as).
const char* kButtons[] = {"a", "b", "x", "y", "lb", "rb", "lt", "rt", "start", "back", "ls", "rs"};
const char* kButtonNames[] = {"A",     "B",    "X",                "Y",
                              "Left bumper", "Right bumper", "Left trigger", "Right trigger",
                              "Start", "Back", "Left stick click", "Right stick click"};

std::vector<Option> ButtonOptions() {
  std::vector<Option> o;
  for (size_t i = 0; i < std::size(kButtons); ++i) o.push_back({kButtons[i], kButtonNames[i]});
  o.push_back({"none", "Nothing"});
  return o;
}

std::string Pretty(const std::string& bind) {
  std::string out;
  for (char c : bind) out += c == ',' ? std::string("  or  ") : std::string(1, c);
  return out;
}

// The game's render scale for an upscaler mode, as the game works it out (render_quality.cpp in each game).
int RenderScaleFor(const std::string& mode, int output_height) {
  double ratio = 0.0;
  if (mode == "native") ratio = 1.0;
  if (mode == "quality") ratio = 1.5;
  if (mode == "balanced") ratio = 1.7;
  if (mode == "performance") ratio = 2.0;
  if (ratio <= 0.0) return 0;
  const int scale = std::clamp(int(std::lround(std::max(1, output_height) / ratio / 720.0)), 1, 8);
  if (mode == "performance") return std::max(1, std::min(scale, RenderScaleFor("quality", output_height) - 1));
  return scale;
}

// --------------------------------------------------------- game sections ---
// A toggle kept in the launcher's own settings (for the Launcher section, which sits among a game's settings in the
// single game layout).
bool LauncherToggle(App& app, Rows& r, const std::string& label, const std::string& help, const char* key, bool def) {
  trg::SettingsStore& ls = app.launcher_settings();
  bool v = ls.GetBool(key, def);
  if (!r.ToggleValue(label, help, v, def)) return false;
  ls.SetBool(key, v);
  ls.Save();
  return true;
}

// The launcher's own options (Settings on the collection's Home, the Launcher section in the single game layout).
void LauncherGeneralRows(App& app, Rows& r, bool single) {
  LauncherToggle(app, r, single ? "Install game updates by themselves" : "Install game updates by themselves",
                 single ? "New versions of the port download and install when the launcher starts."
                        : "New versions of the games download and install when the launcher starts.",
                 "auto_update", true);
  LauncherToggle(app, r, "Install launcher updates by themselves", "A new version of this launcher downloads when it "
                 "starts, then it restarts into it.", "update_check", true);
  if (LauncherToggle(app, r, "Interface sounds", "Soft sounds as you move around the launcher.", "ui_sounds", true))
    sound::SetEnabled(app.launcher_settings().GetBool("ui_sounds", true));
  if (LauncherToggle(app, r, "Fullscreen", "The launcher fills the screen. F11 switches at any time.", "fullscreen",
                     true)) {
    const bool want = app.launcher_settings().GetBool("fullscreen", true);
    if (want != IsFullscreen(app.window())) SetFullscreen(app.window(), want);
  }
}

void LauncherUpdateRows(App& app, Rows& r) {
  trg::UpdatesState& up = app.self_updates();
  const trg::UpdaterConfig& cfg = app.self_updater();
  // The launcher's own updates (the TRG updater's state, kept by App::PollSelfUpdate).
  r.Info("Launcher version", Project().version);
  if (UnderRecompLauncher()) {
    r.Paragraph("RecompLauncher keeps this up to date.");
    return;
  }
  if (up.task.running()) {
    r.Progress(up.task.label(), up.task.fraction());
  } else if (up.restart_ready) {
    if (r.Button("Restart now", "Starts the new version of the launcher.")) {
      if (trg::RestartProgram()) app.Quit();
      else up.message = "Could not restart by itself. Close the launcher and start it again.";
    }
  } else if (trg::UpdateWaiting(up)) {
    const trg::Release rel = *up.check.found;
    if (r.Button("Install version " + rel.version, "Downloads the new launcher and puts it in place. Your games, "
                 "saves and settings stay as they are.")) {
      up.installing = true;
      up.message.clear();
      trg::InstallReport* out = &up.report;
      const trg::UpdaterConfig c = cfg;
      up.task.Start("Downloading version " + rel.version,
                    [c, rel, out](trg::Task& t) { return trg::InstallUpdate(t, c, rel, out); });
    }
  } else if (r.Button("Check for launcher updates", "Looks for a new version of the launcher now.")) {
    trg::StartUpdateCheck(up, cfg, "stable");
  }
  if (!up.message.empty()) r.Paragraph(up.message);
}

// Shaders (GameInfo::prepares_shaders): the shader screen's results, and building them again.
void ShaderRows(App& app, int g, Rows& r) {
  const GameInfo& game = Games()[g];
  trg::SettingsStore& ls = app.launcher_settings();
  const bool ready = ShadersReady(ls, game);
  const long long count = ShaderCount(ls, game);
  r.Paragraph("The game builds its shaders before you play, so it never pauses to build an effect the first time it "
              "appears. This happens once for each version of the port and its title update.");
  r.Info("Shaders", ready ? (count > 0 ? std::to_string(count) + " ready" : std::string("Ready")) : "Not prepared yet");
  r.Info("Built for", ShaderStamp(game));
  LauncherToggle(app, r, "Prepare before playing", "Play shows the shader screen first when they need building. Off: "
                 "the game builds them as you play (it may pause now and then).", "shaders_before_play", true);
  if (app.state(g) == GameState::kInstalled &&
      r.Button(ready ? "Rebuild shaders" : "Prepare shaders now",
               ready ? "Builds every shader again. Use it if the game shows wrong effects after a driver update."
                     : "Builds the shaders now.",
               ready ? "Rebuild" : "Start")) {
    ForgetShaders(ls, game);
    app.OpenShaders(g, true);
  }
}

// Add-ons (GameInfo::title_update, GameInfo::dlc): what is installed, adding and removing them.
void AddonRows(App& app, int g, Rows& r) {
  const GameInfo& game = Games()[g];
  GameUi& gu = app.game_ui(g);
  const bool busy = gu.jobs.task.running();
  if (busy) r.Progress(gu.jobs.task.label(), gu.jobs.task.fraction());
  if (!gu.jobs.message.empty() && !busy && gu.jobs.message_is_error) r.Paragraph(gu.jobs.message, false);
  if (HasTitleUpdateStep(game)) {
    r.Heading("TITLE UPDATE");
    std::string version;
    const bool on = TitleUpdateInstalled(game, &version);
    const TitleUpdateInfo& tu = game.title_update;
    r.Info(tu.name, on ? "Installed, version " + version : tu.required ? std::string("Needed") : "Not installed");
    if (tu.note) r.Paragraph(tu.note);
    if (r.Button(on ? "Install it again" : "Install the title update",
                 "Your title update package (from your console's 000B0000 folder), or a folder holding it.",
                 on ? "Choose" : "Install") && !busy)
      app.OpenSetup(g, PickFor::kTitleUpdate);
    if (on && !tu.required &&
        r.Button("Take the title update off", "Puts the game's own files back. You can install it again later.") &&
        !busy) {
      GameJobs* jobs = &gu.jobs;
      const GameInfo* gi = &game;
      Confirm("Take the title update off?", "The game's own files go back in place.", "Take it off",
              [jobs, gi] { StartRemoveTitleUpdate(*gi, *jobs); });
    }
  }
  if (!game.dlc.empty()) {
    r.Heading("DOWNLOADABLE CONTENT");
    for (const DlcInfo& d : game.dlc) {
      const bool in = DlcInstalled(game, d);
      const std::string help = (d.description ? std::string(d.description) + " " : std::string()) +
                               (in ? "A removes it from this PC (your package stays where it is)."
                                   : d.required ? "The port needs this one." : "Optional.");
      if (r.Button(d.name, help, in ? "Installed" : d.required ? "Needed" : "Not installed") && !busy) {
        if (in) {
          GameJobs* jobs = &gu.jobs;
          const GameInfo* gi = &game;
          const DlcInfo* dl = &d;
          Confirm("Remove " + std::string(d.name) + "?", "It is deleted from this PC. You can install it again "
                  "from your package.", "Remove", [jobs, gi, dl] { StartRemoveDlc(*gi, *dl, *jobs); });
        } else {
          app.OpenSetup(g, PickFor::kDlc);
        }
      }
    }
    if (r.Button("Add downloadable content", "Your DLC packages (from your console's 00000002 folder), or the folder "
                 "holding them. Every one the port uses is installed.", "Choose") && !busy)
      app.OpenSetup(g, PickFor::kDlc);
  }
  r.Info("Add-ons folder", AddonsDir(game));
}

std::vector<Section> GameSections(App& app, int g) {
  trg::SettingsStore& st = *app.game_ui(g).settings;
  std::vector<Section> s;

  s.push_back({"Display", [&st, &app, g](Rows& r) {
    r.Choice("Window mode", "Fullscreen fills your screen. Windowed opens a window you can move and resize.",
             "fullscreen", Games()[g].fullscreen_default ? "true" : "false",
             {{"true", "Fullscreen"}, {"false", "Windowed"}});
    // The windowed size: window_width and window_height together (logical pixels, so Windows display scaling
    // still applies). Not the SDK's "resolution" preset, which also changes the game's own video mode
    // (the guest stays at 1280 x 720).
    if (Project().features.output_resolution) {
      // One size for both: what the game draws at and shows, and the window's size when windowed.
      static const int sizes[][2] = {{0, 0}, {1280, 720}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
      static const std::vector<std::string> names = {"Your screen", "1280 \xC3\x97 720", "1920 \xC3\x97 1080",
                                                     "2560 \xC3\x97 1440", "3840 \xC3\x97 2160"};
      const int w = st.GetInt("window_width", 1920), h = st.GetInt("window_height", 1080);
      int cur = -1;
      for (int i = 0; i < int(std::size(sizes)); ++i)
        if (sizes[i][0] == w && sizes[i][1] == h) cur = i;
      if (r.ChoiceIndex("Resolution", "The size the game is drawn at and shown, and the size of its window when "
                        "windowed. Higher sizes look sharper and need a faster graphics card.", cur, names, 2) &&
          cur >= 0) {
        SetOutput(st, Games()[g], sizes[cur][0], sizes[cur][1]);
      }
    } else {
      static const int sizes[][2] = {{0, 0}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
      static const std::vector<std::string> names = {"Automatic", "1280 \xC3\x97 720", "1600 \xC3\x97 900",
                                                     "1920 \xC3\x97 1080", "2560 \xC3\x97 1440", "3840 \xC3\x97 2160"};
      const int w = st.GetInt("window_width", 0), h = st.GetInt("window_height", 0);
      int cur = -1;
      for (int i = 0; i < int(std::size(sizes)); ++i)
        if (sizes[i][0] == w && sizes[i][1] == h) cur = i;
      if (r.ChoiceIndex("Window size", "The size of the window when the game is windowed.", cur, names, 0)) {
        st.SetInt("window_width", sizes[cur][0]);
        st.SetInt("window_height", sizes[cur][1]);
        st.Save();
      }
    }
    r.Choice("Monitor", "Which screen the game opens on.", "monitor", "0",
             {{"0", "Main"}, {"1", "Second"}, {"2", "Third"}, {"3", "Fourth"}});
    // VSync is the presenter's tearing setting (as in King Kong), not the game side "vsync", which paces the
    // game itself.
    {
      bool on = !st.GetBool("d3d12_allow_variable_refresh_rate_and_tearing", true);
      if (r.ToggleValue("Vertical sync", "Matches the picture to your screen and stops tearing.", on, false)) {
        st.SetBool("d3d12_allow_variable_refresh_rate_and_tearing", !on);
        st.SetBool("vulkan_allow_present_mode_immediate", !on);
        st.Save();
      }
    }
    // <prefix>frame_rate: each game paces itself to this (game_side frame pacing; 0 is no limit); 60 by default.
    if (Project().features.frame_rate) {
      std::vector<Option> rates;
      for (const std::string& v : Project().frame_rates) rates.push_back({v, v == "0" ? "No limit" : v});
      const std::string help = std::to_string(Games()[g].console_frame_rate) + " is how the game ran on the Xbox 360. "
          "Higher is smoother and the game still runs at the right speed. No limit runs as fast as your PC allows.";
      if (!Games()[g].folder) {
        r.Choice("Frame rate", help, K("frame_rate"), "60", rates);
      } else {
        // Games that share one program and settings file (GameInfo::folder) keep their own frame rate in the
        // launcher's settings; Play passes it to the game (App::LaunchGame).
        trg::SettingsStore& ls = app.launcher_settings();
        const std::string key = FrameRateKey(Games()[g]);
        const std::string now = ls.Get(key.c_str(), "60");
        std::vector<std::string> names;
        int cur = -1, def = -1;
        for (size_t i = 0; i < rates.size(); ++i) {
          names.push_back(rates[i].label);
          if (rates[i].value == now) cur = int(i);
          if (rates[i].value == "60") def = int(i);
        }
        if (r.ChoiceIndex("Frame rate", help, cur, names, def) && cur >= 0) {
          ls.Set(key.c_str(), rates[cur].value);
          ls.Save();
        }
      }
    }
    r.Toggle("Keep the original shape", "Keeps the picture 16:9 with black bars instead of stretching it to fill "
             "a screen of another shape.", "present_letterbox", true);
  }});

  s.push_back({"Graphics", [&st](Rows& r) {
    // Upscaler and its mode as in King Kong Recompiled 1.9.x: the mode picks
    // the render scale from the screen when the game starts (game_side/render_quality.cpp); with the upscaler
    // off the render resolution is chosen directly. Without that hook only the upscaler and the resolution show.
    const bool upscaler = Project().features.upscaler;
    const bool modes = upscaler && Project().features.render_quality;
    if (upscaler && r.Choice("Upscaler", std::string("Scales the picture up to your screen. AMD FSR 1 works on any graphics card, "
                 "NVIDIA NIS suits NVIDIA cards. Off draws at the ") +
                 (Project().features.output_resolution ? "resolution chosen under Display."
                                                       : "render resolution you choose."),
                 "present_effect", "bilinear",
                 {{"bilinear", "Off"}, {"fsr", "AMD FSR 1"}, {"nis", "NVIDIA NIS"}})) {
      const bool on = st.Get("present_effect", "bilinear") != "bilinear";
      if (modes && on && st.Get(K("render_quality"), "custom") == "custom") st.Set(K("render_quality"), "quality");
      if (modes && !on) st.Set(K("render_quality"), "custom");
      st.Save();
    }
    if (modes && st.Get("present_effect", "bilinear") != "bilinear") {
      SDL_DisplayMode dm{};
      int screen_h = SDL_GetDesktopDisplayMode(0, &dm) == 0 ? dm.h : 1080;
      // With the Resolution row the modes scale from the chosen resolution (game side render_quality.cpp does the
      // same), the screen only for "Your screen".
      const bool chosen = Project().features.output_resolution && st.GetInt("window_height", 0) > 0;
      if (chosen) screen_h = st.GetInt("window_height", 0);
      const int scale = RenderScaleFor(st.Get(K("render_quality"), "quality"), screen_h);
      const std::string draws = scale > 0 ? (chosen ? "At " : "On your ") + std::to_string(screen_h) +
                                                (chosen ? "p the game draws at " : "p screen the game draws at ") +
                                                std::to_string(1280 * scale) + " \xC3\x97 " +
                                                std::to_string(720 * scale) + "."
                                          : std::string();
      r.Choice("Upscaler mode", "Quality draws closest to your screen, Performance draws smaller for speed. The "
               "game draws in steps of its original 720p, so two modes can give the same size. " + draws,
               K("render_quality"), "quality",
               {{"native", "Native"}, {"quality", "Quality"}, {"balanced", "Balanced"}, {"performance", "Performance"}});
    } else if (!Project().features.output_resolution) {  // with it, Display's Resolution row sets the draw size
      r.Choice("Render resolution", "Draws the game at a higher resolution for a sharper picture. Higher settings "
               "need a faster graphics card.", "resolution_scale", "1",
               {{"1", "Original (720p)"}, {"2", "2x (1440p)"}, {"3", "3x (4K)"}, {"4", "4x"}, {"5", "5x"},
                {"6", "6x"}});
    }
    r.Choice("Anti aliasing", "Smooths jagged edges.", "swap_post_effect", "fxaa",
             {{"none", "Off"}, {"fxaa", "FXAA"}, {"fxaa_extreme", "FXAA strong"}});
    r.Choice("Texture filtering", "Keeps ground and wall textures sharp when seen at an angle.",
             "anisotropic_override", "3",
             {{"-1", "Original"}, {"2", "2x"}, {"3", "4x"}, {"4", "8x"}, {"5", "16x"}});
  }});

  if (Project().features.controller_options) s.push_back({"Controller", [&st](Rows& r) {
    r.Toggle("Invert horizontal", "Turns the camera the other way left and right.", K("invert_x"), false);
    r.Toggle("Invert vertical", "Turns the camera the other way up and down.", K("invert_y"), false);
    r.SliderInt("Camera sensitivity", "How fast the right stick turns the camera.", K("stick_sensitivity"), 100, 25,
                200, 5, "%d%%");
    r.SliderInt("Stick deadzone", "How far a stick moves before the game notices.", K("deadzone"), 0, 0, 40, 1,
                "%d%%");
    r.SliderInt("Vibration", "How strongly the controller rumbles.", K("vibration"), 100, 0, 100, 5, "%d%%");
    r.Heading("BUTTON REMAPPING");
    static const std::vector<Option> options = ButtonOptions();
    for (size_t i = 0; i < std::size(kButtons); ++i) {
      const std::string key = std::string("remap_") + kButtons[i];
      r.Choice(std::string(kButtonNames[i]) + " acts as", "What the game sees when you press this button.",
               K(key.c_str()), kButtons[i], options);
    }
    (void)st;
  }});

  if (Project().features.keyboard_mouse) s.push_back({"Keyboard and mouse", [&st, g](Rows& r) {
    r.Toggle("Keyboard and mouse", "Play with the keyboard and mouse instead of a controller.", "mnk_mode", false);
    r.Toggle("Mouse look", "The mouse turns the camera. Off: the look keys do.", "mnk_mouse", false);
    // A game with its own mouse look hook turns its camera directly, with its own setting; the others turn the
    // mouse into a right stick push (the runtime's mnk_sensitivity).
    if (Games()[g].own_mouse_look) {
      r.SliderFloat("Mouse sensitivity", "How fast the mouse turns the camera. The same mouse movement always turns "
                    "it the same amount, at any speed.", K("mouse_sensitivity"), 1.0f, 0.1f, 5.0f, 0.1f, "%.1f");
      r.Toggle("Invert mouse up and down", "Moving the mouse up looks down.", K("mouse_invert_y"), false);
    } else {
      r.SliderFloat("Mouse sensitivity", "How fast the mouse turns the camera.", "mnk_sensitivity", 1.0f, 0.1f, 5.0f,
                    0.1f, "%.1f");
    }
    r.Heading("KEYS");
    for (const Bind& b : kBinds) {
      const std::string cur = st.Get(b.key, b.def);
      if (r.KeyBind(b.label, Pretty(cur))) {
        const char* key = b.key;
        trg::SettingsStore* store = &st;
        CaptureKey(b.label, [store, key](ImGuiKey k) {
          const std::string name = KeyName(k);
          if (name.empty()) return false;
          store->Set(key, name);
          store->Save();
          return true;
        });
      }
    }
    if (r.Button("Reset keys", "Puts every key back to how it started.")) {
      trg::SettingsStore* store = &st;
      Confirm("Reset keys?", "Every key goes back to how it started.", "Reset", [store] {
        for (const Bind& b : kBinds) store->Set(b.key, b.def);
        store->Save();
      });
    }
  }});

  s.push_back({"Audio", [](Rows& r) {
    r.Toggle("Mute", "Turns all game sound off.", "audio_mute", false);
  }});

  if (!Games()[g].languages.empty()) s.push_back({"Language", [g](Rows& r) {
    const auto& langs = Games()[g].languages;
    std::vector<Option> options;
    for (const auto& [value, name] : langs) options.push_back({value, name});
    r.Choice("Language", "The language the game is shown in, as on an Xbox 360 set to it. Used from the next "
             "start.", "user_language", langs.front().first, options);
  }});

  // The game's own sections (GameInfo::extra_sections), as the project lists them: a new section, or more rows at the
  // end of one of the launcher's own with the same name.
  for (const ExtraSection& extra : Games()[g].extra_sections) {
    if (!extra.name) continue;
    const ExtraSection* sec = &extra;
    auto rows = [sec](Rows& r) {
      if (sec->intro) r.Paragraph(sec->intro);
      for (const ExtraChoice& c : sec->choices) {
        if (!c.label || !c.key) continue;
        std::vector<Option> options;
        for (const ExtraOption& o : c.options) options.push_back({o.value, o.label});
        r.Choice(c.label, c.help ? c.help : "", c.raw ? c.key : K(c.key), c.def ? c.def : "", options);
      }
      for (const ExtraToggle& t : sec->toggles)
        if (t.label && t.key) r.Toggle(t.label, t.help ? t.help : "", t.raw ? t.key : K(t.key), t.def);
    };
    auto same = std::find_if(s.begin(), s.end(), [sec](const Section& o) { return std::strcmp(o.name, sec->name) == 0; });
    if (same == s.end()) {
      s.push_back({extra.name, rows});
    } else {
      same->draw = [own = same->draw, rows](Rows& r) {
        own(r);
        rows(r);
      };
    }
  }

  s.push_back({"Achievements", [&app, g](Rows& r) {
    if (app.state(g) != GameState::kInstalled) {
      r.Paragraph("Install the game to see its achievements.");
      return;
    }
    GameAchievements& ach = app.achievements(g);
    // Notifications in game (game_side/achievement_toast.cpp), as in the TRG ports.
    trg::SettingsStore& st = *app.game_ui(g).settings;
    if (!Project().features.achievement_toasts) {
      if (Project().features.achievement_chime) {
        r.Heading("NOTIFICATIONS");
        r.Toggle("Sound", "The chime that plays with each achievement pop up.", K("achievement_sound"), true);
        r.SliderInt("Volume", "How loud the chime is.", K("achievement_volume"), 80, 0, 100, 5, "%d%%");
      }
    } else {
    r.Heading("NOTIFICATIONS");
    r.Toggle("Notifications", "A pop up when you unlock an achievement in game.", K("achievement_toasts"), true);
    r.Toggle("Sound", "The chime that plays with each pop up.", K("achievement_sound"), true);
    r.SliderInt("Volume", "How loud the chime is.", K("achievement_volume"), 80, 0, 100, 5, "%d%%");
    if (r.Button("Test notification", "Shows a sample notification right now, with the chime.")) {
      if (!st.GetBool(K("achievement_toasts"), true)) {
        app.SetToast("Notifications are off. Switch them on to see the test.");
      } else {
        static int next = 0;
        const Texture icon = ach.icons.empty() ? app.art().Get(g, ArtKind::kGrid) : ach.icons[size_t(next++) % ach.icons.size()];
        dash::ShowAchievement(icon, "Test achievement", 10, st.GetBool(K("achievement_sound"), true),
                              st.GetInt(K("achievement_volume"), 80));
      }
    }
    }
    if (!ach.list_found) {
      r.Paragraph("Start the game once to see its achievements.");
      return;
    }
    r.Heading("ACHIEVEMENTS");
    char line[96];
    std::snprintf(line, sizeof line, "%d of %d unlocked   \xC2\xB7   %d of %d G", ach.unlocked, int(ach.cards.size()),
                  ach.points, ach.total_points);
    r.Paragraph(line, false);
    for (size_t i = 0; i < ach.cards.size(); ++i) r.Achievement(ach.icons[i], ach.cards[i]);
  }});

  if (Games()[g].prepares_shaders) s.push_back({"Shaders", [&app, g](Rows& r) { ShaderRows(app, g, r); }});
  if (HasAddonSteps(Games()[g])) s.push_back({"Add-ons", [&app, g](Rows& r) { AddonRows(app, g, r); }});

  s.push_back({"Saves and install", [&app, g](Rows& r) {
    const GameInfo& game = Games()[g];
    GameUi& gu = app.game_ui(g);
    const GameState st = app.state(g);
    const bool busy = gu.manage.running();
    if (busy) r.Progress(gu.manage.label(), gu.manage.fraction());
    r.Heading("SAVES");
    if (r.Button("Back up saves", "Makes a zip of your saves in the backups folder.", "Back up now") && !busy)
      gu.manage.Start("Backing up", [&game](trg::Task& t) { return BackupSavesJob(t, game); });
    for (const Backup& b : app.backups(g)) {
      if (r.Button("Backup from " + b.label, "Puts this backup in place of your saves. Your current saves are "
                   "backed up first.", "Restore") && !busy) {
        const std::string path = b.path;
        GameUi* u = &gu;
        Confirm("Restore this backup?", "Your current saves are backed up first, so you can go back.", "Restore",
                [u, &game, path] {
                  u->manage.Start("Restoring", [&game, path](trg::Task& t) {
                    return RestoreBackupJob(t, game, path);
                  });
                });
      }
    }
    if (r.Button("Open the save folder", "Where the game keeps your profile, saves and achievements."))
      trg::OpenInFileManager(SavesDir(game));
    if (r.Button("Open the backups folder", "Your save backups.")) trg::OpenInFileManager(BackupsDir(game));
    if (r.Button("Delete saves", "Removes your saves. A backup is made first.") && !busy) {
      GameUi* u = &gu;
      Confirm("Delete your saves?", "A backup is made first, so you can restore them later.", "Delete",
              [u, &game] { u->manage.Start("Deleting saves", [&game](trg::Task& t) { return DeleteSavesJob(t, game); }); });
    }
    r.Heading("INSTALL");
    const bool disc = game.source == InstallSource::kDisc;
    if (r.Button("Open the game folder", disc ? "The game's program files and the files from your disc."
                                              : "The game's program files and the files from your copy."))
      trg::OpenInFileManager(GameDir(game));
    if (st == GameState::kInstalled &&
        r.Button(disc ? "Reinstall from disc" : "Reinstall from your copy",
                 disc ? "Copies the game files from your disc image again." : "Copies the game files from your package again."))
      app.OpenInstall(g);
    if (st != GameState::kNotDownloaded &&
        r.Button("Remove game", "Deletes the game from this PC. Your saves and backups stay.") && !busy &&
        !app.game_running()) {
      GameUi* u = &gu;
      App* a = &app;
      Confirm("Remove " + std::string(game.title) + "?", "The game is deleted from this PC. Your saves and backups "
              "are kept.", "Remove", [u, a, &game] {
                u->manage.Start("Removing", [&game](trg::Task& t) { return RemoveGameJob(t, game); });
                (void)a;
              });
    }
  }});

  s.push_back({"Updates", [&app, g](Rows& r) {
    const GameInfo& game = Games()[g];
    GameJobs& jobs = app.game_ui(g).jobs;
    const std::string v = InstalledVersion(game);
    r.Info("Version", v.empty() ? "Not downloaded" : v);
    if (UnderRecompLauncher()) r.Paragraph("RecompLauncher keeps this up to date.");
    else if (jobs.task.running()) r.Progress(jobs.task.label(), jobs.task.fraction());
    else if (r.Button("Check for updates", "Looks for a new version now and installs it."))
      StartDownload(game, jobs);
    if (!jobs.message.empty() && !jobs.task.running()) r.Paragraph(jobs.message);
    if (r.Button("Release notes", "What is new in each version, on GitHub."))
      trg::OpenUrl(std::string("https://github.com/") + Project().repo + "/releases");
    r.Info("Releases from", Project().repo);
  }});

  if (Project().layout == Layout::kSingleGame) {
    s.push_back({"Launcher", [&app](Rows& r) {
      LauncherGeneralRows(app, r, true);
      LauncherUpdateRows(app, r);
      if (r.Button("Open the launcher folder", "Where the game, its add-ons, backups and cached art are kept."))
        trg::OpenInFileManager(LauncherDir());
    }});
  }

  s.push_back({"About", [&app, g](Rows& r) {
    const GameInfo& game = Games()[g];
    char id[16];
    std::snprintf(id, sizeof id, "%08X", game.title_id);
    r.Paragraph(std::string(game.title) + " for PC, made by static recompilation of the Xbox 360 game. You need "
                "your own " + (game.source == InstallSource::kDisc ? "disc." : "copy of the game."));
    r.Info("Game", game.title);
    r.Info("Xbox 360 title ID", id);
    // A detail the project leaves out (nullptr or "") is not shown.
    auto info = [&](const char* label, const char* value) {
      if (value && *value) r.Info(label, value);
    };
    info("Media ID", game.media_id);
    info(game.source == InstallSource::kDisc ? "Disc version" : "Game version", game.copy_version);
    if (game.copy_name && *game.copy_name)
      r.Info(game.source == InstallSource::kDisc ? "Disc image" : "Package",
             std::string(game.copy_name) + (game.copy_size && *game.copy_size ? std::string(", ") + game.copy_size : ""));
    info("SHA1", game.copy_sha1);
    info("MD5", game.copy_md5);
    info("CRC32", game.copy_crc32);
    if (HasTitleUpdateStep(game)) {
      const TitleUpdateInfo& tu = game.title_update;
      r.Info("Title update", std::string(tu.name) + (tu.version ? std::string(", version ") + tu.version : ""));
      if (tu.copy_name) r.Info("Tested update", std::string(tu.copy_name) + (tu.copy_size ? ", " + std::string(tu.copy_size) : ""));
      if (tu.copy_sha1) r.Info("Update SHA1", tu.copy_sha1);
    }
    if (Project().layout == Layout::kSingleGame) {
      if (!Project().about.empty()) r.Paragraph(Project().about);
      r.Info("Launcher", Project().version);
      r.Info("Game art", "SteamGridDB");
    }
    r.Info("Settings file", GameSettingsPath(game));
    if (r.Button("Reset all settings", "Puts every setting of this game back to how it started.")) {
      trg::SettingsStore* store = app.game_ui(g).settings.get();
      Confirm("Reset all settings?", "Every setting of " + std::string(game.title) + " goes back to how it started.",
              "Reset", [store] {
                store->ResetToDefaults();
                store->Save();
              });
    }
  }});
  return s;
}

}  // namespace

int FindGameSection(App& app, int g, const char* name) {
  const std::vector<Section> sections = GameSections(app, g);
  for (size_t i = 0; i < sections.size(); ++i)
    if (std::string_view(sections[i].name) == name) return int(i);
  return -1;
}

void DrawGameSettings(App& app, int g) {
  GameUi& gu = app.game_ui(g);
  const std::vector<Section> sections = GameSections(app, g);
  if (SettingsScreen(gu.settings_view, {Games()[g].title, "Settings"}, sections, gu.settings.get(),
                     app.art().Blur(g)))
    app.OpenHub(g);
}

// ---------------------------------------------------- collection screen ---
void DrawCollection(App& app) {
  std::vector<Section> s;
  s.push_back({"General", [&app](Rows& r) { LauncherGeneralRows(app, r, false); }});
  s.push_back({"Updates", [&app](Rows& r) { LauncherUpdateRows(app, r); }});
  s.push_back({"About", [](Rows& r) {
    if (!Project().about.empty()) r.Paragraph(Project().about);
    r.Info("Version", Project().version);
    r.Info("Game art", "SteamGridDB");
    if (r.Button("Open the launcher folder", "Where the games, backups and cached art are kept."))
      trg::OpenInFileManager(LauncherDir());
  }});
  if (SettingsScreen(app.collection_view(), {"Home", "Settings"}, s, &app.launcher_settings(), app.art().Blur(0)))
    app.OpenHome();
}

}  // namespace trg::hub
