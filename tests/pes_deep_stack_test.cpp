// PES recurses some 17,500 deep in its own start, and a translated function's frame is some 480 bytes: more than the 8 MB Linux gives a
// stack. After os::KeepClear a program recurses that deep and deeper, whatever limit it was started with.
#include <cstdio>

#include "os/fixed_memory.hpp"

namespace {

constexpr int kFrame = 4096, kDepth = 8192;  // 32 MB

int Down(int depth) {
  volatile char frame[kFrame];
  frame[0] = static_cast<char>(depth);
  const int below = depth ? Down(depth - 1) : 0;
  return below + frame[0] * 0;
}

}  // namespace

int main(int, char** argv) {
  if (!os::KeepClear(argv)) return 1;
  std::printf("%d\n", Down(kDepth));
  return 0;
}
