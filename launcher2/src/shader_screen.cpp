// The shader screen (launcher3 design A): the game builds its shaders before it is played (shaders.h). The logo,
// then a big percentage, a bar, the steps the game reports and a tip. B stops (the game carries on from its cache
// next time). When it finishes the game starts; when it fails the player can try again or play anyway.

#include <algorithm>
#include <cstdio>
#include <string>

#include "app.h"
#include "shaders.h"
#include "sounds.h"

namespace trg::hub {
namespace {

using namespace dash;

std::string Thousands(long long n) {
  std::string s = std::to_string(n);
  for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
  return s;
}

std::string TimeLeft(double seconds) {
  if (seconds < 1) return "almost done";
  char b[48];
  if (seconds < 90)
    std::snprintf(b, sizeof b, "about %d s left", int(seconds + 0.5));
  else
    std::snprintf(b, sizeof b, "about %d min left", int(seconds / 60.0 + 0.5));
  return b;
}

std::string Upper(std::string s) {
  for (char& c : s)
    if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
  return s;
}

double g_failed_shown = -1;  // the failure's buttons were shown (once per failure)

}  // namespace

void DrawShaders(App& app, int gi) {
  const Frame& f = F();
  const GameInfo& g = Games()[size_t(gi)];
  ShaderJob& job = app.shader_job();
  const ShaderProgress& p = job.progress();
  const double now = ImGui::GetTime();

  switch (job.state()) {
    case ShaderJob::State::kDone:
      MarkShadersReady(app.launcher_settings(), g, p.total > 0 ? p.total : p.done);
      job.Reset();
      app.RefreshStates();
      app.SetToast("Shaders ready. Starting " + std::string(g.title) + ".");
      app.OpenHome();
      if (app.state(gi) == GameState::kInstalled) app.Play(gi);
      return;
    case ShaderJob::State::kFailed:
      if (g_failed_shown < 0) {
        g_failed_shown = now;
        App* a = &app;
        Choose("Shaders could not be prepared", job.error(), "Try again",
               [a, gi] {
                 g_failed_shown = -1;
                 a->StartShaders(gi);
               },
               "Play anyway",
               [a, gi] {
                 g_failed_shown = -1;
                 a->shader_job().Reset();
                 a->SkipShadersThisTime(gi);
                 a->OpenHome();
                 a->Play(gi);
               });
      } else if (!ModalOpen()) {  // closed with B: back Home
        g_failed_shown = -1;
        job.Reset();
        app.OpenHome();
        return;
      }
      break;
    case ShaderJob::State::kStopped:
    case ShaderJob::State::kIdle:
      if (!ModalOpen()) {
        job.Reset();
        app.OpenHome();
        return;
      }
      break;
    default:
      break;
  }
  if (Pressed(Btn::kB) && job.running()) {
    sound::Play(sound::Sound::kBack);
    job.Stop();
    job.Reset();
    app.SetToast("Stopped. The shaders carry on from where they got to next time.");
    app.OpenHome();
    return;
  }

  // Art.
  f.dl->AddRectFilled(f.o, f.end, IM_COL32(8, 8, 10, 255));
  if (const Texture& hero = app.art().Get(gi, ArtKind::kHero)) Backdrop(hero, 0.85f, 0.72f);
  Shade();
  f.dl->AddRectFilledMultiColor(ImVec2(f.o.x, f.Y(380)), f.end, Black(0.0f), Black(0.0f), Black(0.75f), Black(0.75f));
  {
    const float y = f.Y(22);
    const ImVec2 t = TextSize(f.bold, 13, "TRG");
    const ImVec2 ca(f.X(48), y), cb(ca.x + t.x + 14 * f.s, y + t.y + 6 * f.s);
    f.dl->AddRectFilled(ca, cb, IM_COL32(63, 209, 122, 255), 4 * f.s);
    Text(f.bold, 13, ImVec2(ca.x + 7 * f.s, ca.y + 3 * f.s), IM_COL32(4, 20, 11, 255), "TRG");
    Text(f.semibold, 13, ImVec2(cb.x + 10 * f.s, ca.y + 3 * f.s), White(0.7f), Upper("PREPARING " + std::string(g.title)));
  }
  TopBar({});

  // Logo.
  const Texture& logo = app.art().Get(gi, ArtKind::kLogo);
  if (logo) {
    float w = 340 * f.s, h = w * float(logo.height) / float(logo.width);
    if (h > 170 * f.s) {
      h = 170 * f.s;
      w = h * float(logo.width) / float(logo.height);
    }
    f.dl->AddImage(ImTextureRef(logo.id), ImVec2(f.X(48), f.Y(250) - h), ImVec2(f.X(48) + w, f.Y(250)));
  } else {
    Text(f.bold, 52, f.P(48, 170), White(), g.title);
  }

  // Heading, percentage and bar.
  const float fr = p.total > 0 ? std::clamp(float(double(p.done) / double(p.total)), 0.0f, 1.0f) : -1.0f;
  Text(f.semibold, 28, f.P(48, 410), White(), "Preparing shaders");
  Text(f.regular, 15, f.P(48, 448), White(0.75f),
       "Done once for each version, so the game never pauses to build an effect the first time it appears.");
  if (fr >= 0) {
    char pct[16];
    std::snprintf(pct, sizeof pct, "%d%%", int(fr * 100.0f));
    TextRight(f.regular, 52, ImVec2(f.R(48), f.Y(396)), White(), pct);
    std::string sub = Thousands(p.done) + " of " + Thousands(p.total);
    if (job.started() >= 0 && fr > 0.02f) {
      const double spent = now - job.started();
      sub += "  \xC2\xB7  " + TimeLeft(spent / double(fr) - spent);
    }
    TextRight(f.regular, 14, ImVec2(f.R(48), f.Y(456)), White(0.66f), sub);
  } else {
    TextRight(f.regular, 15, ImVec2(f.R(48), f.Y(440)), White(0.66f),
              job.running() ? (p.state.empty() ? "Starting the game..." : "Getting ready...") : "");
  }
  {
    const ImVec2 a(f.X(48), f.Y(482)), b(f.R(48), f.Y(490));
    f.dl->AddRectFilled(a, b, White(0.14f), 4 * f.s);
    if (fr >= 0) {
      const ImVec2 e(a.x + (b.x - a.x) * fr, b.y);
      for (int i = 3; i > 0; --i)
        f.dl->AddRectFilled(ImVec2(a.x, a.y - float(i) * 2 * f.s), ImVec2(e.x, b.y + float(i) * 2 * f.s),
                            IM_COL32(63, 209, 122, 14), 8 * f.s);
      f.dl->AddRectFilledMultiColor(a, e, IM_COL32(63, 209, 122, 255), IM_COL32(185, 247, 192, 255),
                                    IM_COL32(185, 247, 192, 255), IM_COL32(63, 209, 122, 255));
    } else {
      Bar(a, b, -1.0f, IM_COL32(63, 209, 122, 255));
    }
  }

  // The steps the game reports (or its current stage).
  {
    float x = f.X(48);
    const float y = f.Y(508);
    auto item = [&](const std::string& label, bool done) {
      const ImU32 col = done ? White(0.66f) : White();
      if (done) {
        const ImVec2 c(x + 6 * f.s, y + 9 * f.s);
        const ImVec2 pts[3] = {ImVec2(c.x - 5 * f.s, c.y), ImVec2(c.x - 1.5f * f.s, c.y + 3.5f * f.s),
                               ImVec2(c.x + 5 * f.s, c.y - 4 * f.s)};
        f.dl->AddPolyline(pts, 3, IM_COL32(63, 209, 122, 255), ImDrawFlags_None, 2.2f * f.s);
      } else {
        f.dl->AddCircleFilled(ImVec2(x + 6 * f.s, y + 9 * f.s), 4 * f.s, White(), 12);
      }
      Text(f.regular, 14, ImVec2(x + 20 * f.s, y), col, label);
      x += 20 * f.s + TextSize(f.regular, 14, label).x + 28 * f.s;
    };
    if (!p.steps.empty()) {
      for (const ShaderStep& s : p.steps) item(s.label, s.total > 0 && s.done >= s.total);
    } else if (!p.stage.empty()) {
      item(p.stage, false);
    }
  }

  // Tip.
  {
    const ImVec2 a(f.X(48), f.Y(570)), b(f.X(648), f.Y(632));
    Card(a, b, 0.09f);
    const ImVec2 t = TextSize(f.bold, 11, "TIP");
    const ImVec2 ta(a.x + 18 * f.s, a.y + (b.y - a.y - t.y - 6 * f.s) * 0.5f);
    f.dl->AddRectFilled(ta, ImVec2(ta.x + t.x + 12 * f.s, ta.y + t.y + 6 * f.s), IM_COL32(159, 232, 184, 255), 4 * f.s);
    Text(f.bold, 11, ImVec2(ta.x + 6 * f.s, ta.y + 3 * f.s), IM_COL32(4, 20, 11, 255), "TIP");
    Text(f.regular, 14, ImVec2(ta.x + t.x + 26 * f.s, a.y + (b.y - a.y) * 0.5f - 9 * f.s), White(0.8f),
         "Hold Back and Start in game to come back to this launcher at any time.");
  }

  TextRight(f.regular, 13, ImVec2(f.R(150), f.B(31)), White(0.5f), "Stopping is safe: it carries on next time");
  HintBar({{Btn::kB, "Stop"}});
}

}  // namespace trg::hub
