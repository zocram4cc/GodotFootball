#include "made_up.hpp"

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

namespace pes::made_up {
namespace {

constexpr unsigned kLimit_s = 120;  // for one copy of the match
constexpr unsigned kAboveTheStack = 0x100;  // a call's home space and its arguments on the stack, which some functions use up as room

struct Listed {
  const char* name;
  void (*function)(PesState&);
  Body body;
  const char* where;  // the function whose call it waits for; null: between two frames
  bool waits = false;
};
std::vector<Listed>& Cases() {
  static std::vector<Listed> cases;
  return cases;
}
std::string g_only = std::getenv("PES_MADE_UP_ONLY") ? std::getenv("PES_MADE_UP_ONLY") : "";
int g_frame = 0;

[[noreturn]] void RunInCopy(const Listed& one, PesState& s) {
  g_is_a_copy = true;
  std::signal(SIGALRM, SIG_DFL);
  alarm(kLimit_s);
  s.mem.wlog = nullptr, s.mem.wold = nullptr;
  StartTallyAnew();
  const PesState at_start = s;
  auto* const stack = reinterpret_cast<uint8_t*>(s.gpr[4]);
  uint8_t arguments[kAboveTheStack] = {};
  if (one.where) std::memcpy(arguments, stack, sizeof arguments);  // of the call the case waits for
  for (int round = 0; round < kRounds; ++round) {
    if (one.where) std::memcpy(stack, arguments, sizeof arguments);
    std::memcpy(s.gpr, at_start.gpr, sizeof s.gpr);
    std::memcpy(s.xmm, at_start.xmm, sizeof s.xmm);
    Case c(s, one.function, (std::strtoull(one.name, nullptr, 16) << 20) ^ (uint64_t(g_frame) << 10) ^ uint64_t(round));
    one.body(c);
  }
  ForTallies([&](const char* name, uint64_t calls, uint64_t differ, uint64_t by_itself) {
    if (!std::strcmp(name, one.name))
      std::fprintf(stderr, "made up %s, frame %d: %llu calls, %llu differ%s\n", name, g_frame, static_cast<unsigned long long>(calls),
                   static_cast<unsigned long long>(differ), by_itself ? ", by itself" : "");
    else if (by_itself) std::fprintf(stderr, "made up %s, frame %d: in it %s differs, by itself\n", one.name, g_frame, name);
  });
  std::fflush(stderr);
  KeepLineCounts();
  _exit(0);
}

void Try(const Listed& one, PesState& s) {
  std::fflush(stderr);
  const pid_t copy = fork();
  if (copy == 0) RunInCopy(one, s);
  int ended = 0;
  while (copy > 0 && waitpid(copy, &ended, 0) < 0) {}
  if (copy < 0) std::fprintf(stderr, "made up %s, frame %d: no copy of the match\n", one.name, g_frame);
  else if (WIFSIGNALED(ended)) std::fprintf(stderr, "made up %s, frame %d: ENDED by signal %d\n", one.name, g_frame, WTERMSIG(ended));
  else if (WEXITSTATUS(ended)) std::fprintf(stderr, "made up %s, frame %d: ENDED with %d\n", one.name, g_frame, WEXITSTATUS(ended));
}

// In ours and in no check's PES side: a function is called.
void OnCall(PesState& s, const char* name) {
  if (g_is_a_copy) return;
  bool waits = false;
  for (Listed& one : Cases()) {
    if (!one.waits) continue;
    if (!std::strcmp(one.where, name)) one.waits = false, Try(one, s);
    else waits = true;
  }
  if (!waits) g_before_call = nullptr;
}

}  // namespace

bool List(const char* name, void (*function)(PesState&), Body body, const char* where) {
  Cases().push_back({name, function, body, where});
  return true;
}

uint64_t Case::Room(uint64_t bytes) {
  const uint64_t at = Room(bytes, 0);
  for (uint64_t b = 0; b < bytes; ++b) At<uint8_t>(at + b) = uint8_t(random_());
  return at;
}
uint64_t Case::Room(uint64_t bytes, uint8_t fill) {
  const uint64_t at = uint64_t(reinterpret_cast<uintptr_t>(std::aligned_alloc(16, (bytes + 31) & ~uint64_t{15})));
  std::memset(reinterpret_cast<void*>(at), fill, (bytes + 31) & ~uint64_t{15});
  return at;
}

// As 0x140A48A30 and its like look them up (src/pes/match_registry).
uint64_t Case::PartOf(uint64_t table, int which) { return At<uint64_t>(Main() + table + 40 * uint64_t(which)); }

void AfterFrame(PesState& s, int frame) {
  static const int every = std::getenv("PES_MADE_UP") ? std::atoi(std::getenv("PES_MADE_UP")) : 0;
  if (every <= 0 || frame % every) return;
  g_frame = frame;
  for (Listed& one : Cases()) {
    if (!g_only.empty() && g_only.find(one.name) == std::string::npos) continue;
    if (!one.where) Try(one, s);
    else if (one.waits) std::fprintf(stderr, "made up %s, frame %d: the match did not call %s\n", one.name, frame, one.where);
    else one.waits = true, g_before_call = OnCall;
  }
}

}  // namespace pes::made_up
