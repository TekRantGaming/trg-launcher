// A stand-in for a recompiled game, for testing the launcher without a real port.
//
// Copy it to games/<id>/<exe> (for the 3.0 example: games/sneak_king/sneak_king.exe) beside a game/ folder with a
// default.xex (addons_test --make-samples writes one), then use the launcher as usual:
//   - with --<prefix>prepare_shaders=true and --<prefix>shader_progress=<file> it "prepares shaders": it rewrites
//     the progress file the launcher's shader screen reads (shaders.h) for a few seconds, then exits 0;
//   - otherwise it is "playing": it waits two seconds and closes, so the launcher comes back.
// Environment, for repeatable tests and screenshots:
//   TRG_FAKE_SHADER_TOTAL=<n>     how many shaders (default 4210)
//   TRG_FAKE_SHADER_SECONDS=<s>   how long preparing takes (default 6)
//   TRG_FAKE_SHADER_HOLD_AT=<pct> stops counting at that percentage and waits there (until it is stopped)
//   TRG_FAKE_SHADER_FAIL=1        fails half way, with a message

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <algorithm>

namespace {

std::string Arg(int argc, char** argv, const std::string& suffix) {
  // --<any prefix><suffix>=value
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    const size_t eq = a.find('=');
    if (a.rfind("--", 0) != 0 || eq == std::string::npos) continue;
    const std::string name = a.substr(2, eq - 2);
    if (name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
      return a.substr(eq + 1);
  }
  return {};
}

long long Env(const char* name, long long def) {
  const char* v = std::getenv(name);
  return v && *v ? std::atoll(v) : def;
}

// The whole file each time, through a temporary file, so the launcher never reads half of it.
void Write(const std::string& file, const std::string& state, const std::string& stage, long long done,
           long long total, const std::string& message, int step) {
  const std::filesystem::path path = std::filesystem::u8path(file);
  std::filesystem::path tmp = path;
  tmp += ".tmp";
  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    f << "state = " << state << "\nstage = " << stage << "\ndone = " << done << "\ntotal = " << total << "\n";
    if (!message.empty()) f << "message = " << message << "\n";
    f << "step = Reading the shader list;1;1\n";
    f << "step = Merged with your cache;" << (step >= 1 ? 1 : 0) << ";1\n";
    f << "step = Compiling pipelines for your graphics card;" << done << ";" << total << "\n";
  }
  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);
}

}  // namespace

int main(int argc, char** argv) {
  const std::string prepare = Arg(argc, argv, "prepare_shaders");
  const std::string progress = Arg(argc, argv, "shader_progress");
  if (prepare != "true" || progress.empty()) {
    std::this_thread::sleep_for(std::chrono::seconds(2));  // "playing"
    return 0;
  }
  const long long total = Env("TRG_FAKE_SHADER_TOTAL", 4210);
  const long long seconds = Env("TRG_FAKE_SHADER_SECONDS", 6);
  const long long hold = Env("TRG_FAKE_SHADER_HOLD_AT", -1);
  const bool fail = Env("TRG_FAKE_SHADER_FAIL", 0) != 0;
  Write(progress, "running", "Reading the shader list", 0, total, "", 0);
  std::this_thread::sleep_for(std::chrono::milliseconds(400));
  const int ticks = int(std::max<long long>(1, seconds * 10));
  for (int i = 0; i <= ticks; ++i) {
    const long long done = total * i / ticks;
    if (fail && done * 2 >= total) {
      Write(progress, "failed", "Compiling pipelines", done, total,
            "The graphics driver stopped while building a shader. Update your graphics driver and try again.", 1);
      return 3;
    }
    if (hold >= 0 && done * 100 >= total * hold) {
      Write(progress, "running", "Compiling pipelines", total * hold / 100, total, "", 1);
      for (;;) std::this_thread::sleep_for(std::chrono::seconds(1));  // until the launcher stops it
    }
    Write(progress, "running", "Compiling pipelines", done, total, "", 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  Write(progress, "done", "Done", total, total, "", 1);
  return 0;
}
