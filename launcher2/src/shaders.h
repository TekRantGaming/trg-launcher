// Shader preparation (GameInfo::prepares_shaders): before the first Play, and again after the game or its title
// update changes, the launcher runs the game in its shader building mode and shows its progress on the shader
// screen, so the first minutes of play do not stutter.
//
// The game is started with
//   --game_data_root=<games/<id>/game>  <from_launcher_flag>
//   --<prefix>prepare_shaders=true  --<prefix>shader_progress=<games/<id>/shader-progress.txt>
// and rewrites the progress file while it works (whole file each time, key = value lines):
//   state = running            running, done or failed
//   stage = Compiling pipelines
//   done = 1234
//   total = 4000
//   message = ...              when failed: why, in words for the player
//   step = Reading the shader list;1;1     zero or more: label;done;total (the screen lists them)
// then exits (0 when done). Stopping kills the process; the game carries on from its cache next time.
// The game side helper is launcher2/game_side/shared/shader_prepare.cpp.
#pragma once

#include <string>
#include <vector>

#include <trg/settings.h>

#include "games.h"

namespace trg::hub {

struct ShaderStep {
  std::string label;
  long long done = 0, total = 0;
};

struct ShaderProgress {
  std::string state;  // "" until the game writes the file
  std::string stage, message;
  long long done = 0, total = 0;
  std::vector<ShaderStep> steps;
};

std::string ShaderProgressPath(const GameInfo& game);
bool ReadShaderProgress(const std::string& utf8_file, ShaderProgress* out);

// What the shaders were built for: the port's version and the title update's ("1.2.0|1.0.2.0"). They are built
// again when this changes.
std::string ShaderStamp(const GameInfo& game);
// The launcher's own settings keep the stamp of the last finished build (shaders_ready_<id>) and its count.
// With GameInfo::verifies_shaders it is also false while the store does not match the game's manifest.
bool ShadersReady(trg::SettingsStore& launcher, const GameInfo& game);
std::string ShaderStorePath(const GameInfo& game);  // <game dir>/cache/shaders
bool ShaderStoreIntact(const GameInfo& game);        // every file in shader-manifest.txt still matches
void MarkShadersReady(trg::SettingsStore& launcher, const GameInfo& game, long long count);
void ForgetShaders(trg::SettingsStore& launcher, const GameInfo& game);  // Rebuild shaders
long long ShaderCount(trg::SettingsStore& launcher, const GameInfo& game);  // 0 when unknown

class ShaderJob {
 public:
  enum class State { kIdle, kRunning, kDone, kFailed, kStopped };
  ~ShaderJob();
  // Starts the game in its shader mode. `extra` are more arguments (testing). False (and `error`) when it could
  // not be started.
  bool Start(const GameInfo& game, const std::vector<std::string>& extra, std::string* error);
  void Poll(double now);  // reads the progress file, notices the game ending
  void Stop();            // ends the game's shader mode now (it carries on next time)
  void Reset() { state_ = State::kIdle; }
  State state() const { return state_; }
  bool running() const { return state_ == State::kRunning; }
  const ShaderProgress& progress() const { return progress_; }
  double started() const { return started_; }
  int game() const { return game_; }
  const std::string& error() const { return error_; }

 private:
  void Ended(int exit_code);
  State state_ = State::kIdle;
  ShaderProgress progress_;
  std::string file_, error_;
  void* process_ = nullptr;
  double started_ = -1, last_read_ = -1;
  int game_ = -1;
};

}  // namespace trg::hub
