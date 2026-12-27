// A program of ours run beside this one: its standard output is read here, and lines are written to its standard input.
#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace os {

class Child {
 public:
  Child();
  ~Child();  // ends it
  Child(const Child&) = delete;
  Child& operator=(const Child&) = delete;

  // argv[0] is the program, UTF-8. `ahead`: how many bytes of output it may be ahead of the reader, as far as the system grants it. "" or what went wrong.
  std::string Start(const std::vector<std::string>& argv, size_t ahead);
  void Stop();
  bool Runs() const;  // it was started, and neither stopped nor found gone

  enum class Got { kBytes, kNothingYet, kGone };
  // Takes what there is, at most `room` bytes, into `to`; with `wait` it waits for the first byte.
  Got Read(void* to, size_t room, bool wait, size_t* taken);
  bool Write(const std::string& text);

 private:
  struct Handles;
  std::unique_ptr<Handles> handles_;
};

}  // namespace os
