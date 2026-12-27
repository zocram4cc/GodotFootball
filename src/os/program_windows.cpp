#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <shlobj.h>
#include <windows.h>

#include <atomic>
#include <thread>

#include "os/program.hpp"

extern "C" const IMAGE_DOS_HEADER __ImageBase;

namespace os {
namespace {

void (*g_told)(const char*, uint64_t, bool);
std::atomic<uint64_t> g_end_ms{0};  // of GetTickCount64; 0: never

LONG WINAPI OnFault(EXCEPTION_POINTERS* fault) {
  const EXCEPTION_RECORD& what = *fault->ExceptionRecord;
  const bool access = what.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && what.NumberParameters >= 2;
  g_told(access                                                 ? "no memory"
         : what.ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION  ? "an illegal instruction"
         : what.ExceptionCode == EXCEPTION_STACK_OVERFLOW       ? "the stack is full"
         : what.ExceptionCode == EXCEPTION_INT_DIVIDE_BY_ZERO   ? "a division by zero"
                                                                : "a fault",
         access ? uint64_t(what.ExceptionInformation[1]) : uint64_t(what.ExceptionAddress), false);
  return EXCEPTION_EXECUTE_HANDLER;
}

}  // namespace

void OnTrouble(void (*told)(const char*, uint64_t, bool)) {
  g_told = told;
  SetUnhandledExceptionFilter(OnFault);
}
void EndAfter(unsigned seconds) {
  constexpr uint64_t kMsPerS = 1000;
  constexpr DWORD kLookEvery_ms = 500;
  static const bool watches = [] {
    std::thread([] {
      for (;; Sleep(kLookEvery_ms))
        if (const uint64_t end = g_end_ms; end && GetTickCount64() > end && g_told) g_told("time ran out", 0, true);
    }).detach();
    return true;
  }();
  (void)watches;
  g_end_ms = seconds ? GetTickCount64() + seconds * kMsPerS : 0;
}

bool WriteOut(const void* bytes, size_t count) {
  const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
  for (const char* p = static_cast<const char*>(bytes); count > 0;) {
    DWORD n = 0;
    if (!WriteFile(out, p, DWORD(count), &n, nullptr) || !n) return false;
    p += n, count -= n;
  }
  return true;
}
std::string ArrivedInput() {
  static const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
  static bool open = GetFileType(in) == FILE_TYPE_PIPE;
  std::string arrived;
  for (DWORD there = 0; open;) {
    if (!PeekNamedPipe(in, nullptr, 0, nullptr, &there, nullptr)) open = false;
    else if (!there) break;
    else {
      const size_t before = arrived.size();
      DWORD n = 0;
      arrived.resize(before + there);
      open = ReadFile(in, arrived.data() + before, there, &n, nullptr);
      arrived.resize(before + n);
    }
  }
  return arrived;
}

tm LocalTime(time_t at) {
  tm t;
  localtime_s(&t, &at);
  return t;
}
std::filesystem::path Documents() {
  wchar_t* found = nullptr;
  std::filesystem::path folder = ".";
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &found))) folder = found;
  CoTaskMemFree(found);
  return folder;
}
int Callers(void** frames, int most) { return CaptureStackBackTrace(0, DWORD(most), frames, nullptr); }
const char* ProgramStart() { return reinterpret_cast<const char*>(&__ImageBase); }

}  // namespace os
#endif
