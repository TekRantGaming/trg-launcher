// The setup screen (launcher3 design A; 2.0 uses it too for games with add-ons): the steps to a playable game,
// shown as chips along the top. Your copy (the game's own files) -> Title update -> Add-ons (DLC) -> Shaders ->
// Play, with the steps the game does not have left out. Each step lists what was found on this PC as buttons (the
// file picker cannot be used with a controller), a file picker, and on the right what the port was made with.
// Finishing a step moves on to the next by itself; the last opens the shader screen or Home.

#include <algorithm>
#include <cstdio>
#include <filesystem>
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

enum class Step { kCopy, kTitleUpdate, kDlc, kShaders, kPlay };

struct SetupState {
  Step step = Step::kCopy;
  RowsState rows[3];
  std::string note;  // the last step's result, shown above the next step's rows
};
SetupState su;

std::vector<Step> StepsOf(const GameInfo& g) {
  std::vector<Step> s = {Step::kCopy};
  if (HasTitleUpdateStep(g)) s.push_back(Step::kTitleUpdate);
  if (!g.dlc.empty()) s.push_back(Step::kDlc);
  if (g.prepares_shaders) s.push_back(Step::kShaders);
  s.push_back(Step::kPlay);
  return s;
}

const char* StepName(Step s) {
  switch (s) {
    case Step::kCopy: return "Your copy";
    case Step::kTitleUpdate: return "Title update";
    case Step::kDlc: return "Add-ons";
    case Step::kShaders: return "Shaders";
    case Step::kPlay: return "Play";
  }
  return "";
}

bool StepDone(App& app, const GameInfo& g, Step s) {
  switch (s) {
    case Step::kCopy: return BaseInstalled(g);
    case Step::kTitleUpdate: {
      std::string v;
      return TitleUpdateInstalled(g, &v) && (!g.title_update.version || v.empty() || v == g.title_update.version);
    }
    case Step::kDlc: return DlcInstalledCount(g) == int(g.dlc.size());
    case Step::kShaders: return ShadersReady(app.launcher_settings(), g);
    case Step::kPlay: return false;
  }
  return false;
}

// A step can be opened once the game's own files are in.
bool StepOpen(const GameInfo& g, Step s) {
  return s == Step::kCopy || ((s == Step::kTitleUpdate || s == Step::kDlc) && BaseInstalled(g));
}

// The first step still to do after `from`, as the player moves on.
Step NextStep(App& app, const GameInfo& g, Step from) {
  const std::vector<Step> steps = StepsOf(g);
  bool after = false;
  for (Step s : steps) {
    if (s == from) {
      after = true;
      continue;
    }
    if (!after) continue;
    if (s == Step::kTitleUpdate && StepDone(app, g, s)) continue;
    // DLC is offered once on the way through, unless all of it is in already.
    if (s == Step::kDlc && StepDone(app, g, s)) continue;
    return s;
  }
  return Step::kPlay;
}

// Leaves setup for the next thing: the shader screen when shaders need building, else Home.
void Finish(App& app, int gi, Step next) {
  const GameInfo& g = Games()[size_t(gi)];
  app.RefreshStates();
  if (next == Step::kShaders || (next == Step::kPlay && app.ShadersWanted(gi))) {
    if (app.state(gi) == GameState::kInstalled) {
      app.OpenShaders(gi, true);
      return;
    }
  }
  if (app.state(gi) == GameState::kInstalled) app.SetToast(std::string(g.title) + " is ready to play.");
  app.OpenHome();
}

void GoTo(App& app, int gi, Step next) {
  if (next == Step::kShaders || next == Step::kPlay) {
    Finish(app, gi, next);
    return;
  }
  su.step = next;
  sound::Play(sound::Sound::kSelect);
}

// ------------------------------------------------------------- drawing -----
void Chips(App& app, int gi, const std::vector<Step>& steps, float y) {
  const Frame& f = F();
  const GameInfo& g = Games()[size_t(gi)];
  float x = f.X(48);
  for (size_t i = 0; i < steps.size(); ++i) {
    const Step s = steps[i];
    const bool cur = s == su.step, done = StepDone(app, g, s);
    const std::string label = StepName(s);
    const ImVec2 t = TextSize(f.regular, 14, label);
    const ImVec2 a(x, y), b(x + t.x + 54 * f.s, y + 34 * f.s);
    f.dl->AddRectFilled(a, b, cur ? White(0.18f) : White(0.07f), 17 * f.s);
    const ImVec2 c(a.x + 17 * f.s, a.y + 17 * f.s);
    f.dl->AddCircleFilled(c, 11 * f.s, done ? IM_COL32(63, 209, 122, 255) : White(0.14f), 24);
    if (done) {
      const ImVec2 pts[3] = {ImVec2(c.x - 5 * f.s, c.y), ImVec2(c.x - 1.5f * f.s, c.y + 3.5f * f.s),
                             ImVec2(c.x + 5 * f.s, c.y - 4 * f.s)};
      f.dl->AddPolyline(pts, 3, IM_COL32(4, 20, 11, 255), ImDrawFlags_None, 2.2f * f.s);
    } else {
      const std::string n = std::to_string(i + 1);
      const ImVec2 nt = TextSize(f.bold, 12, n);
      Text(f.bold, 12, ImVec2(c.x - nt.x * 0.5f, c.y - nt.y * 0.5f), White(), n);
    }
    Text(cur ? f.semibold : f.regular, 14, ImVec2(a.x + 36 * f.s, a.y + (34 * f.s - t.y) * 0.5f),
         cur ? White() : White(done ? 0.8f : 0.55f), label);
    if (StepOpen(g, s) && s != su.step && Clicked(a, b)) GoTo(app, gi, s);
    x = b.x + 10 * f.s;
  }
}

void Facts(ImVec2 a, float w, const char* title, const std::vector<std::pair<std::string, std::string>>& lines,
           const std::string& foot) {
  const Frame& f = F();
  const float line_h = 25 * f.s;
  const float foot_h = foot.empty() ? 0 : TextSize(f.regular, 12, foot, w - 40).y + 16 * f.s;
  const ImVec2 b(a.x + w * f.s, a.y + 58 * f.s + line_h * float(lines.size()) + foot_h + 12 * f.s);
  Card(a, b, 0.08f);
  Text(f.semibold, 17, ImVec2(a.x + 20 * f.s, a.y + 18 * f.s), White(), title);
  float y = a.y + 52 * f.s;
  for (const auto& [label, value] : lines) {
    Text(f.regular, 13, ImVec2(a.x + 20 * f.s, y), White(0.55f), label);
    float size = 13;
    while (size > 9 && TextSize(f.regular, size, value).x > (w - 150) * f.s) size -= 0.5f;
    TextRight(f.regular, size, ImVec2(b.x - 20 * f.s, y + (13 - size) * 0.5f * f.s), White(0.92f), value);
    y += line_h;
  }
  if (!foot.empty()) Text(f.regular, 12, ImVec2(a.x + 20 * f.s, y + 8 * f.s), White(0.5f), foot, w - 40);
}

void TitleUpdateCard(const GameInfo& g, ImVec2 a, float w) {
  const TitleUpdateInfo& tu = g.title_update;
  char id[16];
  std::snprintf(id, sizeof id, "%08X", g.title_id);
  std::vector<std::pair<std::string, std::string>> lines = {{"Update", tu.name}};
  if (tu.version) lines.push_back({"Game version", tu.version});
  lines.push_back({"Needed", tu.required ? "Yes, Play waits for it" : "No"});
  lines.push_back({"Title ID", id});
  if (tu.copy_name) lines.push_back({"Tested file", tu.copy_name});
  if (tu.copy_size) lines.push_back({"File size", tu.copy_size});
  if (tu.copy_sha1) lines.push_back({"SHA1", tu.copy_sha1});
  std::string installed;
  if (TitleUpdateInstalled(g, &installed)) lines.push_back({"On this PC", "Version " + installed});
  Facts(a, w, "The update this port was made with", lines,
        "Copy it from your console: it is the file in Content\\0000000000000000\\" + std::string(id) +
            "\\000B0000. A folder it was extracted to (with default.xexp) works too. Its game files are kept, so a "
            "reinstalled game gets the update back by itself.");
}

void DlcCard(const GameInfo& g, ImVec2 a, float w) {
  char id[16];
  std::snprintf(id, sizeof id, "%08X", g.title_id);
  std::vector<std::pair<std::string, std::string>> lines;
  for (const DlcInfo& d : g.dlc)
    lines.push_back({d.name, DlcInstalled(g, d) ? "Installed" : d.required ? "Needed" : "Optional"});
  Facts(a, w, "Downloadable content the port uses", lines,
        "Copy the packages from your console: they are the files in Content\\0000000000000000\\" + std::string(id) +
            "\\00000002. Choose one, or the folder holding them, and every one listed here is installed.");
}

std::string Size(long long bytes) {
  char b[32];
  if (bytes >= (1LL << 30))
    std::snprintf(b, sizeof b, "%.2f GB", double(bytes) / double(1LL << 30));
  else
    std::snprintf(b, sizeof b, "%.1f MB", double(bytes) / double(1LL << 20));
  return b;
}

// Choosing files: the picker for a step, or a reminder that it is open.
void PickerRows(App& app, int gi, Rows& r, PickFor what, const std::string& file_title,
                const std::string& file_help, const std::string& folder_title) {
  if (PickerOpen()) {
    r.Paragraph("Choose it in the file window that opened.");
    if (r.Button("Show the file window", "Brings the file window to the front, in case it opened behind."))
      PickerToFront();
    return;
  }
  if (r.Button("Choose package file", file_help)) OpenPicker(app.window(), gi, file_title, false, what);
#if defined(_WIN32)
  if (r.Button("Choose folder", "A folder holding the package (it is searched a few folders deep)."))
    OpenPicker(app.window(), gi, folder_title, true, what);
#else
  (void)folder_title;
#endif
}

void TitleUpdateRows(App& app, int gi, Rows& r) {
  const GameInfo& g = Games()[size_t(gi)];
  GameUi& u = app.game_ui(gi);
  const TitleUpdateInfo& tu = g.title_update;
  std::string para = std::string(g.title) + " for PC is built on " + tu.name +
                     (tu.version ? std::string(" (game version ") + tu.version + ")" : "") +
                     ", so it needs that update from your console too. Its files go over the game's own; those are "
                     "kept, so it can come off again.";
  r.Paragraph(para);
  if (tu.note) r.Paragraph(tu.note);
  if (u.jobs.message_is_error && !u.jobs.message.empty() && u.jobs.kind == GameJobs::Kind::kNone)
    r.Paragraph(u.jobs.message, false);
  app.packages().Start();
  const std::vector<FoundPackage> found = app.packages().FoundAddons(g.title_id, kContentTitleUpdate);
  for (const FoundPackage& p : found) {
    const std::string name = p.display_name.empty() ? std::string("Title update package") : p.display_name;
    if (r.Button(name, "Found on this PC: " + p.path + "  (" + Size(p.size) + ")", "Install"))
      StartTitleUpdateInstall(g, p.path, u.jobs);
  }
  if (app.packages().running())
    r.Paragraph(found.empty() ? "Looking for your title update on this PC..." : "Still looking for others...");
  else if (found.empty())
    r.Paragraph("Your title update was not found on this PC. Choose it yourself below.");
  PickerRows(app, gi, r, PickFor::kTitleUpdate,
             "Choose your " + std::string(g.title) + " title update (in its 000B0000 folder)",
             "The file in the 000B0000 folder. You can also drop it on this window.",
             "Choose the folder with your " + std::string(g.title) + " title update");
  if (!app.packages().running() && r.Button("Search again", "Looks through this PC for it again."))
    app.packages().Rescan();
  if (StepDone(app, g, Step::kTitleUpdate)) {
    if (r.Button("Continue", "It is installed. On to the next step.")) GoTo(app, gi, NextStep(app, g, su.step));
  } else if (!tu.required && r.Button("Skip", "Play without the update. You can add it later in Settings, Add-ons.")) {
    GoTo(app, gi, NextStep(app, g, su.step));
  }
}

void DlcRows(App& app, int gi, Rows& r) {
  const GameInfo& g = Games()[size_t(gi)];
  GameUi& u = app.game_ui(gi);
  bool any_required = false;
  for (const DlcInfo& d : g.dlc) any_required = any_required || (d.required && !DlcInstalled(g, d));
  r.Paragraph(any_required ? "The port needs some downloadable content from your console. Install what is marked "
                             "needed; the rest is up to you."
                           : "Downloadable content from your console is optional. Install any you own: you can add "
                             "more later in Settings, Add-ons.");
  if (u.jobs.message_is_error && !u.jobs.message.empty() && u.jobs.kind == GameJobs::Kind::kNone)
    r.Paragraph(u.jobs.message, false);
  app.packages().Start();
  const std::vector<FoundPackage> found = app.packages().FoundAddons(g.title_id, kContentMarketplace);
  int offered = 0;
  for (const FoundPackage& p : found) {
    const DlcInfo* d = MatchDlcPackage(g, p.path, p.display_name);
    if (!d || DlcInstalled(g, *d)) continue;
    ++offered;
    if (r.Button(d->name, "Found on this PC: " + p.path + "  (" + Size(p.size) + ")", "Install"))
      StartDlcInstall(g, p.path, u.jobs);
  }
  if (app.packages().running())
    r.Paragraph("Looking for downloadable content on this PC...");
  else if (offered == 0 && DlcInstalledCount(g) < int(g.dlc.size()))
    r.Paragraph("No more of it was found on this PC. Choose it yourself below.");
  PickerRows(app, gi, r, PickFor::kDlc, "Choose a " + std::string(g.title) + " DLC package (in its 00000002 folder)",
             "A file in the 00000002 folder. You can also drop it on this window.",
             "Choose the folder with your " + std::string(g.title) + " downloadable content");
  if (!app.packages().running() && r.Button("Search again", "Looks through this PC for it again."))
    app.packages().Rescan();
  if (!any_required && r.Button(DlcInstalledCount(g) > 0 ? "Continue" : "Skip for now", "On to the next step."))
    GoTo(app, gi, NextStep(app, g, su.step));
}

void CopyRows(App& app, int gi, Rows& r) {
  const GameInfo& g = Games()[size_t(gi)];
  if (BaseInstalled(g)) {
    r.Paragraph("Your copy is installed already. Choosing one below installs the game's files again" +
                std::string(TitleUpdateKept(g) ? ", and the title update goes back on by itself." : "."));
    if (r.Button("Continue", "On to the next step.")) GoTo(app, gi, NextStep(app, g, Step::kCopy));
  }
  BaseInstallRows(app, gi, r);
}

int RowsIndex(Step s) { return s == Step::kTitleUpdate ? 1 : s == Step::kDlc ? 2 : 0; }

}  // namespace

void FocusSetup(App& app, int gi, PickFor focus) {
  const GameInfo& g = Games()[size_t(gi)];
  su.note.clear();
  for (RowsState& r : su.rows) r = RowsState();
  if (focus == PickFor::kTitleUpdate && HasTitleUpdateStep(g)) {
    su.step = Step::kTitleUpdate;
  } else if (focus == PickFor::kDlc && !g.dlc.empty()) {
    su.step = Step::kDlc;
  } else if (BaseInstalled(g) && RequiredAddonsMissing(g)) {
    // "Continue setup": the first step still needed.
    su.step = Step::kCopy;
    const Step next = NextStep(app, g, Step::kCopy);
    if (next == Step::kTitleUpdate || next == Step::kDlc) su.step = next;
  } else {
    su.step = Step::kCopy;
  }
  if (!StepOpen(g, su.step)) su.step = Step::kCopy;
}

PickFor SetupDropTarget(App&, int) {
  switch (su.step) {
    case Step::kTitleUpdate: return PickFor::kTitleUpdate;
    case Step::kDlc: return PickFor::kDlc;
    default: return PickFor::kGame;
  }
}

void DrawSetup(App& app, int gi) {
  const Frame& f = F();
  const GameInfo& g = Games()[size_t(gi)];
  GameUi& u = app.game_ui(gi);
  const std::vector<Step> steps = StepsOf(g);

  // A finished job moves setup along.
  const GameJobs::Kind kind = u.jobs.kind;
  if (PollJobs(g, u.jobs)) {
    app.RefreshStates();
    const bool ok = !u.jobs.message_is_error && u.jobs.message != "Cancelled.";
    if (!u.jobs.message.empty()) app.SetToast(u.jobs.message, u.jobs.message_is_error);
    if (ok) {
      if (kind == GameJobs::Kind::kInstall || kind == GameJobs::Kind::kTitleUpdate) {
        GoTo(app, gi, NextStep(app, g, su.step));
        return;
      }
    }
  }
  if (Pressed(Btn::kB)) {
    sound::Play(sound::Sound::kBack);
    app.OpenHome();
    return;
  }
  if (Pressed(Btn::kLB) || Pressed(Btn::kRB)) {
    // Between the steps that can be opened.
    std::vector<Step> open;
    for (Step s : steps)
      if (StepOpen(g, s)) open.push_back(s);
    const auto it = std::find(open.begin(), open.end(), su.step);
    const int i = it == open.end() ? 0 : int(it - open.begin());
    const int n = int(open.size());
    su.step = open[size_t((i + (Pressed(Btn::kRB) ? 1 : n - 1)) % n)];
  }

  // Background: neutral until the game's files are in (nothing from the game is shown before), then its art.
  f.dl->AddRectFilled(f.o, f.end, IM_COL32(9, 11, 15, 255));
  if (BaseInstalled(g) && app.art().Get(gi, ArtKind::kHero)) {
    Backdrop(app.art().Get(gi, ArtKind::kHero), 0.45f, 0.72f);
    Shade();
    f.dl->AddRectFilled(f.o, f.end, Black(0.4f));
  } else {
    const ImVec2 c(f.X(1040), f.Y(300));
    for (int i = 14; i > 0; --i) f.dl->AddCircleFilled(c, float(i) * 30 * f.s, IM_COL32(63, 209, 122, 5), 64);
  }

  // Header: the brand and the steps.
  {
    const float y = f.Y(22);
    const ImVec2 t = TextSize(f.bold, 13, "TRG");
    const ImVec2 ca(f.X(48), y), cb(ca.x + t.x + 14 * f.s, y + t.y + 6 * f.s);
    f.dl->AddRectFilled(ca, cb, IM_COL32(63, 209, 122, 255), 4 * f.s);
    Text(f.bold, 13, ImVec2(ca.x + 7 * f.s, ca.y + 3 * f.s), IM_COL32(4, 20, 11, 255), "TRG");
    Text(f.semibold, 13, ImVec2(cb.x + 10 * f.s, ca.y + 3 * f.s), White(0.7f),
         app.state(gi) == GameState::kInstalled ? "SETUP" : "FIRST-TIME SETUP");
  }
  TopBar({});
  Chips(app, gi, steps, f.Y(64));

  const char* title = su.step == Step::kTitleUpdate ? "Your title update"
                      : su.step == Step::kDlc       ? "Downloadable content"
                                                    : "Your copy of the game";
  Text(f.semibold, 28, f.P(72, 124), White(), title);

  const bool busy = u.jobs.task.running();
  {
    Rows r(su.rows[RowsIndex(su.step)], f.P(48, 172), ImVec2(f.X(720), f.B(70)), true);
    if (busy) {
      r.Progress(u.jobs.task.label(), u.jobs.task.fraction());
      r.Paragraph("You can leave this screen: the work carries on, and setup picks up where it is when you come back.");
      if (r.Button("Cancel", "Stops now. Nothing is left half done: the game's files stay as they were."))
        u.jobs.task.Cancel();
    } else {
      switch (su.step) {
        case Step::kTitleUpdate: TitleUpdateRows(app, gi, r); break;
        case Step::kDlc: DlcRows(app, gi, r); break;
        default: CopyRows(app, gi, r); break;
      }
    }
  }
  const float w = std::max(320.0f, f.size.x / f.s - 752 - 48);
  switch (su.step) {
    case Step::kTitleUpdate: TitleUpdateCard(g, f.P(752, 124), w); break;
    case Step::kDlc: DlcCard(g, f.P(752, 124), w); break;
    default: CopyCard(g, f.P(752, 124), w); break;
  }

  std::vector<Hint> hints = {{Btn::kA, "Select"}, {Btn::kB, "Back"}};
  if (BaseInstalled(g) && steps.size() > 2) {
    hints.push_back({Btn::kLB, ""});
    hints.push_back({Btn::kRB, "Step"});
  }
  HintBar(hints);
}

}  // namespace trg::hub
