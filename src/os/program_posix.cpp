#ifndef _WIN32
#include <execinfo.h>
#include <poll.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>

#include "os/program.hpp"

extern "C" const char __executable_start;

namespace os {
namespace {
void (*g_told)(const char*, uint64_t, bool);
void OnSignal(int which, siginfo_t* info, void*) { g_told(strsignal(which), which == SIGALRM ? 0 : reinterpret_cast<uint64_t>(info->si_addr), which == SIGALRM); }
}  // namespace

void OnTrouble(void (*told)(const char*, uint64_t, bool)) {
  g_told = told;
  struct sigaction on_fault{};
  on_fault.sa_sigaction = OnSignal;
  on_fault.sa_flags = SA_SIGINFO;
  for (const int which : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGALRM}) sigaction(which, &on_fault, nullptr);
}
void EndAfter(unsigned seconds) { alarm(seconds); }

bool WriteOut(const void* bytes, size_t count) {
  for (const char* p = static_cast<const char*>(bytes); count > 0;) {
    const ssize_t n = write(STDOUT_FILENO, p, count);
    if (n <= 0) return false;
    p += n, count -= size_t(n);
  }
  return true;
}
std::string ArrivedInput() {
  static bool open = [] {
    struct stat s;
    return fstat(STDIN_FILENO, &s) == 0 && (S_ISFIFO(s.st_mode) || S_ISSOCK(s.st_mode));
  }();
  std::string arrived;
  for (pollfd in = {STDIN_FILENO, POLLIN, 0}; open && poll(&in, 1, 0) == 1;) {
    char bytes[512];
    const ssize_t n = read(STDIN_FILENO, bytes, sizeof bytes);
    if (n <= 0) open = false;
    else arrived.append(bytes, size_t(n));
  }
  return arrived;
}

tm LocalTime(time_t at) {
  tm t;
  localtime_r(&at, &t);
  return t;
}
std::filesystem::path Documents() {
  const char* const home = std::getenv("HOME");
  return std::filesystem::path(home ? home : ".") / "Documents";
}
int Callers(void** frames, int most) { return backtrace(frames, most); }
const char* ProgramStart() { return &__executable_start; }

}  // namespace os
#endif
