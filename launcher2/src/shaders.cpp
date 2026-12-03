#include "shaders.h"

#include <cstdlib>
#include <filesystem>
#include <cstdint>
#include <fstream>
#include <map>
#include <sstream>

#include "addons.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <signal.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace trg::hub {
namespace fs = std::filesystem;

namespace {

long long ToNumber(const std::string& s) {
  char* end = nullptr;
  const long long v = std::strtoll(s.c_str(), &end, 10);
  return end == s.c_str() ? 0 : v;
}

std::string Trim(std::string s) {
  while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back();
  size_t a = 0;
  while (a < s.size() && (s[a] == ' ' || s[a] == '\t')) ++a;
  s = s.substr(a);
  if (s.size() >= 2 && s.front() == '"' && s.back() == '"') s = s.substr(1, s.size() - 2);
  return s;
}

// Per program folder: games that share one (GameInfo::folder) share its shaders too.
std::string ReadyKey(const GameInfo& g) { return "shaders_ready_" + FolderOf(g); }
std::string CountKey(const GameInfo& g) { return "shaders_count_" + FolderOf(g); }

#if defined(_WIN32)
std::wstring Wide(const std::string& utf8) { return fs::u8path(utf8).make_preferred().wstring(); }
#endif

}  // namespace

std::string ShaderProgressPath(const GameInfo& game) { return GameDir(game) + "/shader-progress.txt"; }

bool ReadShaderProgress(const std::string& utf8_file, ShaderProgress* out) {
  std::ifstream f(fs::u8path(utf8_file), std::ios::binary);
  if (!f) return false;
  ShaderProgress p;
  std::string line;
  while (std::getline(f, line)) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos || line[0] == '#') continue;
    const std::string key = Trim(line.substr(0, eq)), value = Trim(line.substr(eq + 1));
    if (key == "state") p.state = value;
    else if (key == "stage") p.stage = value;
    else if (key == "message") p.message = value;
    else if (key == "done") p.done = ToNumber(value);
    else if (key == "total") p.total = ToNumber(value);
    else if (key == "step") {
      ShaderStep s;
      const size_t a = value.find(';'), b = a == std::string::npos ? a : value.find(';', a + 1);
      s.label = value.substr(0, a);
      if (a != std::string::npos) s.done = ToNumber(value.substr(a + 1));
      if (b != std::string::npos) s.total = ToNumber(value.substr(b + 1));
      p.steps.push_back(s);
    }
  }
  // A file caught while the game was rewriting it can be empty: keep what was read before.
  if (p.state.empty()) return false;
  *out = std::move(p);
  return true;
}

std::string ShaderStamp(const GameInfo& game) {
  std::string tu;
  TitleUpdateInstalled(game, &tu);
  return InstalledVersion(game) + "|" + tu;
}

namespace {

// FNV-1a 64 of the first `length` bytes of a file; false when it is shorter.
bool HashPrefix(const fs::path& file, uint64_t length, uint64_t* out) {
  std::ifstream f(file, std::ios::binary);
  if (!f) return false;
  uint64_t h = 0xcbf29ce484222325ull, left = length;
  char buf[65536];
  while (left > 0) {
    const std::streamsize want = std::streamsize(left < sizeof buf ? left : sizeof buf);
    f.read(buf, want);
    if (f.gcount() != want) return false;
    for (std::streamsize i = 0; i < want; ++i) {
      h ^= uint8_t(buf[i]);
      h *= 0x100000001b3ull;
    }
    left -= uint64_t(want);
  }
  *out = h;
  return true;
}

// The store as it is on disk (names, sizes, times), to check it again only when it changed.
std::string StoreSignature(const fs::path& folder) {
  std::ostringstream s;
  std::error_code ec;
  for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
    if (!it->is_regular_file(ec)) continue;
    s << it->path().u8string().c_str() << '|' << it->file_size(ec) << '|'
      << it->last_write_time(ec).time_since_epoch().count() << '\n';
  }
  return s.str();
}

}  // namespace

std::string ShaderStorePath(const GameInfo& game) { return GameDir(game) + "/cache/shaders"; }

bool ShaderStoreIntact(const GameInfo& game) {
  const fs::path folder = fs::u8path(ShaderStorePath(game));
  static std::map<std::string, std::pair<std::string, bool>> checked;  // game id -> signature, result
  const std::string sig = StoreSignature(folder);
  auto& memo = checked[FolderOf(game)];
  if (!sig.empty() && memo.first == sig) return memo.second;
  bool ok = false;
  if (std::ifstream m(folder / "shader-manifest.txt"); m) {
    std::string line;
    int files = 0;
    ok = true;
    while (ok && std::getline(m, line)) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream in(line);
      std::string name, hash_text;
      uint64_t length = 0, hash = 0;
      if (!(in >> name >> length >> hash_text) || name.find("..") != std::string::npos) {
        ok = false;
        break;
      }
      ok = HashPrefix(folder / fs::u8path(name), length, &hash) && std::strtoull(hash_text.c_str(), nullptr, 16) == hash;
      ++files;
    }
    if (files == 0) ok = false;
  }
  memo = {sig, ok};
  return ok;
}

bool ShadersReady(trg::SettingsStore& launcher, const GameInfo& game) {
  if (launcher.Get(ReadyKey(game)) != ShaderStamp(game)) return false;
  return !game.verifies_shaders || ShaderStoreIntact(game);
}

void MarkShadersReady(trg::SettingsStore& launcher, const GameInfo& game, long long count) {
  launcher.Set(ReadyKey(game), ShaderStamp(game));
  launcher.Set(CountKey(game), std::to_string(count));
  launcher.Save();
}

void ForgetShaders(trg::SettingsStore& launcher, const GameInfo& game) {
  launcher.Set(ReadyKey(game), "");
  launcher.Save();
}

long long ShaderCount(trg::SettingsStore& launcher, const GameInfo& game) {
  return ToNumber(launcher.Get(CountKey(game), "0"));
}

ShaderJob::~ShaderJob() { Stop(); }

bool ShaderJob::Start(const GameInfo& game, const std::vector<std::string>& extra, std::string* error) {
  if (running()) return true;
  progress_ = {};
  error_.clear();
  file_ = ShaderProgressPath(game);
  std::error_code ec;
  fs::remove(fs::u8path(file_), ec);
  const std::string prefix = Project().setting_prefix;
  std::vector<std::string> args = GameStartArgs(game);
  args.push_back("--" + prefix + "prepare_shaders=true");
  args.push_back("--" + prefix + "shader_progress=" + file_);
  const std::string exe = GameExePath(game), dir = GameDir(game);
  for (std::string a : game.shader_args) {
    for (size_t at; (at = a.find("{dir}")) != std::string::npos;) a.replace(at, 5, dir);
    args.push_back(a);
  }
  args.insert(args.end(), extra.begin(), extra.end());
  game_ = -1;
  for (int i = 0; i < GameCount(); ++i)
    if (&Games()[size_t(i)] == &game || std::string(Games()[size_t(i)].id) == game.id) game_ = i;
#if defined(_WIN32)
  std::wstring cmd = L"\"" + Wide(exe) + L"\"";
  for (const std::string& a : args) {
    const size_t eq = a.find('=');
    cmd += eq == std::string::npos ? L" " + Wide(a)
                                   : L" " + Wide(a.substr(0, eq + 1)) + L"\"" + Wide(a.substr(eq + 1)) + L"\"";
  }
  const std::wstring wdir = Wide(dir);
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  // The game's window never takes the focus from the launcher (SDL reads this when it shows a window). Only for
  // this child: set around its start and removed again, or the game started by Play later would open unfocused.
  _putenv_s("SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "0");
  const BOOL started = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr,
                                      wdir.c_str(), &si, &pi);
  _putenv_s("SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "");
  if (!started) {
    if (error) *error = std::string(game.title) + " could not be started to prepare its shaders.";
    return false;
  }
  // In a job that ends with the launcher, so a closed or crashed launcher never leaves it running unseen.
  if (HANDLE job = CreateJobObjectW(nullptr, nullptr)) {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION info{};
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &info, sizeof info);
    AssignProcessToJobObject(job, pi.hProcess);  // the handle stays open until the launcher exits
  }
  ResumeThread(pi.hThread);
  CloseHandle(pi.hThread);
  process_ = pi.hProcess;
#else
  std::vector<std::string> argv_s = {exe};
  argv_s.insert(argv_s.end(), args.begin(), args.end());
  std::vector<char*> argv;
  for (std::string& a : argv_s) argv.push_back(a.data());
  argv.push_back(nullptr);
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addchdir_np(&actions, dir.c_str());
  pid_t pid = 0;
  setenv("SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "0", 1);  // this child only (see the Windows branch)
  const int err = posix_spawn(&pid, exe.c_str(), &actions, nullptr, argv.data(), environ);
  unsetenv("SDL_WINDOW_ACTIVATE_WHEN_SHOWN");
  posix_spawn_file_actions_destroy(&actions);
  if (err != 0) {
    if (error) *error = std::string(game.title) + " could not be started to prepare its shaders.";
    return false;
  }
  process_ = reinterpret_cast<void*>(intptr_t(pid));
#endif
  state_ = State::kRunning;
  started_ = last_read_ = -1;
  return true;
}

void ShaderJob::Poll(double now) {
  if (state_ != State::kRunning) return;
  if (started_ < 0) started_ = now;
  if (now - last_read_ >= 0.2) {
    last_read_ = now;
    ReadShaderProgress(file_, &progress_);
  }
  int code = 0;
#if defined(_WIN32)
  if (!process_ || WaitForSingleObject(static_cast<HANDLE>(process_), 0) != WAIT_OBJECT_0) return;
  DWORD c = 0;
  GetExitCodeProcess(static_cast<HANDLE>(process_), &c);
  CloseHandle(static_cast<HANDLE>(process_));
  code = int(c);
#else
  int wstatus = 0;
  if (!process_ || waitpid(pid_t(reinterpret_cast<intptr_t>(process_)), &wstatus, WNOHANG) <= 0) return;
  code = WIFEXITED(wstatus) ? WEXITSTATUS(wstatus) : -1;
#endif
  process_ = nullptr;
  Ended(code);
}

void ShaderJob::Ended(int exit_code) {
  ReadShaderProgress(file_, &progress_);
  if (progress_.state == "done" && exit_code == 0) {
    state_ = State::kDone;
    return;
  }
  state_ = State::kFailed;
  if (!progress_.message.empty())
    error_ = progress_.message;
  else if (progress_.state.empty())
    error_ = "The game closed before it started on its shaders. Make sure this version of the port can prepare "
             "shaders, or play now and they are built as you play.";
  else
    error_ = "The game stopped while preparing its shaders (exit code " + std::to_string(exit_code) + ").";
}

void ShaderJob::Stop() {
  if (!process_) {
    if (state_ == State::kRunning) state_ = State::kStopped;
    return;
  }
#if defined(_WIN32)
  TerminateProcess(static_cast<HANDLE>(process_), 1);
  WaitForSingleObject(static_cast<HANDLE>(process_), 3000);
  CloseHandle(static_cast<HANDLE>(process_));
#else
  const pid_t pid = pid_t(reinterpret_cast<intptr_t>(process_));
  kill(pid, SIGTERM);
  int wstatus = 0;
  waitpid(pid, &wstatus, 0);
#endif
  process_ = nullptr;
  state_ = State::kStopped;
}

}  // namespace trg::hub
