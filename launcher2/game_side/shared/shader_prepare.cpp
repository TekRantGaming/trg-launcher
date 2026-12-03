// Shader preparation for the launcher's shader screen (GameInfo::prepares_shaders, launcher2/src/shaders.h).
//
// The launcher starts the game with --bk_prepare_shaders=true --bk_shader_progress=<file>. In that mode the game
// builds its shader cache instead of playing (no menus, no sound, ideally no visible window), reports its progress
// through ShaderProgress below, and exits: 0 when done. Stopping kills the process, so keep whatever the cache
// already holds on disk as you go and carry on from it next time.
//
// What "building the cache" means is the port's own: usually loading the shader storage the runtime wrote during
// play (or a shader pack, trg/shader_pack.h) and compiling every pipeline in it for the player's graphics card. This
// file is only the launcher side of the contract; wire Run() into the game where its graphics device exists:
//
//   if (bk::PreparingShaders()) {
//     bk::ShaderProgress progress;
//     progress.Step("Reading the shader list");
//     const auto list = LoadShaderStorage();             // the port's own
//     progress.Step("Compiling pipelines for your graphics card", list.size());
//     for (size_t i = 0; i < list.size(); ++i) {
//       CompilePipeline(list[i]);                          // the port's own
//       progress.Advance(i + 1);
//     }
//     progress.Done();
//     std::exit(0);
//   }
//
// The file the launcher reads (rewritten whole each time, through a temporary file):
//   state = running | done | failed
//   stage = <what is happening now>
//   done = <n>
//   total = <n>
//   message = <why it failed, in words for the player>
//   step = <label>;<done>;<total>      one per step, in order

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <rex/cvar.h>

REXCVAR_DEFINE_BOOL(bk_prepare_shaders, false, "Collection",
                    "Started by the launcher's shader screen: build the shader cache, report progress, then exit");
REXCVAR_DEFINE_STRING(bk_shader_progress, "", "Collection", "Where the shader screen reads progress from");

namespace bk {

bool PreparingShaders() { return REXCVAR_GET(bk_prepare_shaders) && !REXCVAR_GET(bk_shader_progress).empty(); }

class ShaderProgress {
 public:
  // A new step: the earlier ones are shown as done.
  void Step(std::string label, uint64_t total = 1) {
    for (StepState& s : steps_) s.done = s.total;
    steps_.push_back({std::move(label), 0, total});
    Write("running", true);
  }
  // Progress within the current step (written at most ten times a second).
  void Advance(uint64_t done) {
    if (steps_.empty()) Step("Preparing shaders");
    steps_.back().done = done;
    Write("running", false);
  }
  void Done() {
    for (StepState& s : steps_) s.done = s.total;
    Write("done", true);
  }
  void Failed(std::string message) {
    message_ = std::move(message);
    Write("failed", true);
  }

 private:
  struct StepState {
    std::string label;
    uint64_t done, total;
  };

  void Write(const char* state, bool now) {
    const auto t = std::chrono::steady_clock::now();
    if (!now && t - last_ < std::chrono::milliseconds(100)) return;
    last_ = t;
    const std::filesystem::path file = std::filesystem::u8path(REXCVAR_GET(bk_shader_progress));
    std::filesystem::path tmp = file;
    tmp += ".tmp";
    {
      std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
      const StepState* cur = steps_.empty() ? nullptr : &steps_.back();
      f << "state = " << state << "\n";
      if (cur) f << "stage = " << cur->label << "\ndone = " << cur->done << "\ntotal = " << cur->total << "\n";
      if (!message_.empty()) f << "message = " << message_ << "\n";
      for (const StepState& s : steps_) f << "step = " << s.label << ";" << s.done << ";" << s.total << "\n";
    }
    std::error_code ec;
    std::filesystem::rename(tmp, file, ec);  // replaces the old file in one step
  }

  std::vector<StepState> steps_;
  std::string message_;
  std::chrono::steady_clock::time_point last_{};
};

}  // namespace bk
