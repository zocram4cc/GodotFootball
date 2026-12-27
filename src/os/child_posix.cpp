#ifndef _WIN32
#include "os/child.hpp"

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

extern char** environ;

namespace os {

struct Child::Handles {
  pid_t program = -1;
  int output = -1, input = -1;
};

Child::Child() : handles_(std::make_unique<Handles>()) {}
Child::~Child() { Stop(); }
bool Child::Runs() const { return handles_->output >= 0; }

void Child::Stop() {
  if (handles_->output >= 0) close(handles_->output);
  if (handles_->input >= 0) close(handles_->input);
  if (handles_->program > 0) {
    kill(handles_->program, SIGKILL);
    waitpid(handles_->program, nullptr, 0);
  }
  *handles_ = {};
}

std::string Child::Start(const std::vector<std::string>& arguments, size_t ahead) {
  Stop();
  int output[2], input[2];
  if (pipe2(output, O_CLOEXEC) != 0) return strerror(errno);
  if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, input) != 0) {  // not a pipe: writing to a program that is gone must not raise SIGPIPE here
    const std::string why = strerror(errno);
    close(output[0]), close(output[1]);
    return why;
  }
  std::vector<char*> argv;
  for (const std::string& a : arguments) argv.push_back(const_cast<char*>(a.c_str()));
  argv.push_back(nullptr);
  posix_spawn_file_actions_t files;
  posix_spawn_file_actions_init(&files);
  posix_spawn_file_actions_adddup2(&files, input[1], STDIN_FILENO);
  posix_spawn_file_actions_adddup2(&files, output[1], STDOUT_FILENO);
  // Whatever Godot does with SIGPIPE, the program ends when the pipe closes.
  posix_spawnattr_t attributes;
  posix_spawnattr_init(&attributes);
  sigset_t defaults;
  sigemptyset(&defaults);
  sigaddset(&defaults, SIGPIPE);
  posix_spawnattr_setsigdefault(&attributes, &defaults);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGDEF);
  const int failed = posix_spawn(&handles_->program, argv[0], &files, &attributes, argv.data(), environ);
  posix_spawnattr_destroy(&attributes);
  posix_spawn_file_actions_destroy(&files);
  close(output[1]), close(input[1]);
  handles_->output = output[0], handles_->input = input[0];
  if (failed) {
    handles_->program = -1;
    Stop();
    return strerror(failed);
  }
  // The kernel refuses the room to a user whose pipes already hold much (pipe-user-pages-soft), and then the output comes in pieces.
  fcntl(handles_->output, F_SETFL, O_NONBLOCK);
  fcntl(handles_->output, F_SETPIPE_SZ, int(ahead));
  return {};
}

Child::Got Child::Read(void* to, size_t room, bool wait, size_t* taken) {
  *taken = 0;
  if (!Runs()) return Got::kGone;
  for (;;) {
    const ssize_t n = read(handles_->output, to, room);
    if (n > 0) return *taken = size_t(n), Got::kBytes;
    if (n < 0 && errno == EINTR) continue;
    if (n == 0 || errno != EAGAIN) return Got::kGone;
    if (!wait) return Got::kNothingYet;
    pollfd in = {handles_->output, POLLIN, 0};
    poll(&in, 1, -1);
  }
}

bool Child::Write(const std::string& text) {
  return handles_->input >= 0 && send(handles_->input, text.data(), text.size(), MSG_NOSIGNAL | MSG_DONTWAIT) == ssize_t(text.size());
}

}  // namespace os
#endif
