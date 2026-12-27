#ifdef _WIN32
#include "os/child.hpp"

#include <windows.h>

#include <algorithm>

#include "os/file.hpp"

namespace os {
namespace {

// One argument as the C runtime of the started program takes it apart again.
std::wstring Quoted(const std::wstring& argument) {
  std::wstring to = L"\"";
  size_t slashes = 0;
  for (const wchar_t c : argument) {
    if (c == L'"') to.append(slashes + 1, L'\\');  // each before a quote counts twice, and one more is the quote's own
    slashes = c == L'\\' ? slashes + 1 : 0;
    to += c;
  }
  return to.append(slashes, L'\\') + L'"';
}

std::string LastError() {
  char text[256] = {};
  const DWORD error = GetLastError();
  FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, text, sizeof text, nullptr);
  return "error " + std::to_string(error) + ": " + text;
}

void Close(HANDLE& handle) {
  if (handle) CloseHandle(handle);
  handle = nullptr;
}

}  // namespace

struct Child::Handles {
  HANDLE program = nullptr, output = nullptr, input = nullptr;
};

Child::Child() : handles_(std::make_unique<Handles>()) {}
Child::~Child() { Stop(); }
bool Child::Runs() const { return handles_->output != nullptr; }

void Child::Stop() {
  if (handles_->program) {
    TerminateProcess(handles_->program, 1);
    WaitForSingleObject(handles_->program, INFINITE);
  }
  Close(handles_->output), Close(handles_->input), Close(handles_->program);
}

std::string Child::Start(const std::vector<std::string>& arguments, size_t ahead) {
  Stop();
  SECURITY_ATTRIBUTES inherited = {sizeof inherited, nullptr, TRUE};
  HANDLE its_output = nullptr, its_input = nullptr;
  if (!CreatePipe(&handles_->output, &its_output, &inherited, DWORD(ahead)) || !CreatePipe(&its_input, &handles_->input, &inherited, 0)) {
    const std::string why = LastError();
    Close(its_output), Stop();
    return why;
  }
  SetHandleInformation(handles_->output, HANDLE_FLAG_INHERIT, 0);
  SetHandleInformation(handles_->input, HANDLE_FLAG_INHERIT, 0);
  std::wstring line;
  for (const std::string& a : arguments) line += (line.empty() ? L"" : L" ") + Quoted(PathOf(a).wstring());
  STARTUPINFOW how = {};
  how.cb = sizeof how;
  how.dwFlags = STARTF_USESTDHANDLES;
  how.hStdInput = its_input, how.hStdOutput = its_output, how.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION started = {};
  const bool runs = CreateProcessW(PathOf(arguments[0]).c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &how, &started);
  const std::string why = runs ? std::string() : LastError();
  Close(its_output), Close(its_input);
  if (!runs) return Stop(), why;
  CloseHandle(started.hThread);
  handles_->program = started.hProcess;
  return {};
}

Child::Got Child::Read(void* to, size_t room, bool wait, size_t* taken) {
  *taken = 0;
  if (!Runs()) return Got::kGone;
  DWORD there = 0, n = 0;
  if (!PeekNamedPipe(handles_->output, nullptr, 0, nullptr, &there, nullptr)) return Got::kGone;
  if (!there && !wait) return Got::kNothingYet;
  if (!ReadFile(handles_->output, to, there ? std::min(DWORD(room), there) : DWORD(room), &n, nullptr) || !n) return Got::kGone;
  *taken = n;
  return Got::kBytes;
}

bool Child::Write(const std::string& text) {
  DWORD n = 0;
  return handles_->input && WriteFile(handles_->input, text.data(), DWORD(text.size()), &n, nullptr) && n == text.size();
}

}  // namespace os
#endif
