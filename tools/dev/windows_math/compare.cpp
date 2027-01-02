// src/pes/windows_math.hpp beside the library itself: every argument of the functions of one, and many pairs of those of two.
//   g++ -std=c++20 -O2 -ffp-contract=off -fopenmp -I src -o /tmp/compare tools/dev/windows_math/compare.cpp
//   /tmp/compare YOUR/ucrtbase.dll [STEP]     (64-bit, 10.0.19041; STEP 97 for a quick look at every 97th argument)
// Nothing of the library is kept here: it is read from your Windows, and where its functions lie holds for this version alone.
#include <sys/mman.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#include "pes/windows_math.hpp"

namespace {

using One = float(__attribute__((ms_abi))*)(float);
using Two = float(__attribute__((ms_abi))*)(float, float);
constexpr uint64_t kBase = 0x180000000;
constexpr uint32_t kUsesFma = 0xE4E84;  // its switch for fused steps, which PES sets to 0
constexpr uint32_t kSize = 0x100000, kInfinity = 0x7F800000;

template <class T> T Read(const std::vector<char>& file, size_t at) { T x; return std::memcpy(&x, &file.at(at), sizeof x), x; }

uint8_t* Load(const char* path) {
  std::ifstream in(path, std::ios::binary);
  const std::vector<char> file((std::istreambuf_iterator<char>(in)), {});
  if (file.size() < kSize / 2) return nullptr;
  const uint32_t header = Read<uint32_t>(file, 0x3C), size = Read<uint32_t>(file, header + 80);
  auto* at = static_cast<uint8_t*>(mmap(reinterpret_cast<void*>(kBase), size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0));
  if (at == MAP_FAILED) return nullptr;
  for (int i = 0; i < Read<uint16_t>(file, header + 6); ++i) {
    const size_t section = header + 24 + Read<uint16_t>(file, header + 20) + 40 * i;
    std::memcpy(at + Read<uint32_t>(file, section + 12), &file.at(Read<uint32_t>(file, section + 20)), Read<uint32_t>(file, section + 16));
  }
  std::memset(at + kUsesFma, 0, 4);
  return at;
}
bool Same(float a, float b) { return !std::memcmp(&a, &b, 4) || (a != a && b != b); }
float Of(uint32_t bits) { float x; return std::memcpy(&x, &bits, 4), x; }

bool Anywhere(float) { return true; }
bool InOne(float x) { return std::fabs(x) <= 1; }
bool AboveNone(float x) { return x > 0; }

// `in_reach`: the arguments the function has a value for. To the others the library answers by way of its errors, which need a running program.
long Singles(const char* name, One theirs, float (*ours)(float), uint32_t step, bool (*in_reach)(float) = Anywhere) {
  long differ = 0;
#pragma omp parallel for reduction(+ : differ) schedule(dynamic, 1 << 16)
  for (uint32_t i = 0; i < kInfinity / step; ++i)
    for (const uint32_t sign : {0u, 0x80000000u}) if (const float x = Of(i * step | sign); in_reach(x)) differ += !Same(theirs(x), ours(x));
  return std::printf("%-7s %ld differ\n", name, differ), differ;
}

// `worked_out`: whether the library works the pair out; its answers to the rest come from parts that only a running program has ready.
long Pairs(const char* name, Two theirs, float (*ours)(float, float), float (*first)(uint32_t), float (*second)(uint32_t), bool (*worked_out)(float, float), uint32_t step) {
  constexpr int kParts = 64;
  constexpr long kEach = 8000000;
  long differ = 0;
#pragma omp parallel for reduction(+ : differ)
  for (int part = 0; part < kParts; ++part) {
    uint64_t r = part * 0x9E3779B97F4A7C15ull + 1;
    for (long i = 0; i < kEach / step; ++i) {
      r ^= r << 13, r ^= r >> 7, r ^= r << 17;
      const float a = first(uint32_t(r)), b = second(uint32_t(r >> 32));
      if (worked_out(a, b)) differ += !Same(theirs(a, b), ours(a, b));
    }
  }
  return std::printf("%-7s %ld differ\n", name, differ), differ;
}

float Any(uint32_t r) { return r % 97 == 0 ? Of(r & 0x80000000) : r & 1 ? Of(r) : Of((r & 0x807FFFFF) + 0x3C000000 + (r >> 4 & 0x07800000)); }  // half of them as in a match
float Power(uint32_t r) { const float x = float(int(r >> 8) - 0x800000) / 0x800000; return r % 5 == 0 ? std::rint(x * 8) / 4 : r & 1 ? x * 4 : x; }
float Root(uint32_t r) { const float x = float(int(r >> 8) - 0x800000) / 0x800000; return r % 11 == 0 ? 1 + x * 0.07f : r % 7 == 0 ? -std::exp2(x * 30) : std::exp2(x * 30); }

}  // namespace

int main(int count, char** arguments) {
  uint8_t* library = count > 1 ? Load(arguments[1]) : nullptr;
  if (!library) return std::puts("compare YOUR/ucrtbase.dll [STEP]"), 2;
  const uint32_t step = count > 2 ? uint32_t(std::atoi(arguments[2])) : 1;
  const auto one = [&](uint32_t at) { return reinterpret_cast<One>(library + at); };
  const auto two = [&](uint32_t at) { return reinterpret_cast<Two>(library + at); };
  namespace w = pes::windows;
  long differ = Singles("sinf", one(0x20D90), w::sinf, step) + Singles("cosf", one(0x1B9C0), w::cosf, step) + Singles("tanf", one(0x22070), w::tanf, step) +
                Singles("asinf", one(0x22F00), w::asinf, step, InOne) + Singles("acosf", one(0x229D0), w::acosf, step, InOne) + Singles("atanf", one(0x23F20), w::atanf, step) +
                Singles("logf", one(0x1D5E0), w::logf, step, AboveNone);
  differ += Pairs("atan2f", two(0x23AD0), w::atan2f, Any, Any, [](float y, float x) { return y == y && x == x; }, step);
  differ += Pairs("powf", two(0x1F090), w::powf, Root, Power, [](float x, float y) { return std::fabs(y * std::log2(std::fabs(double(x)))) < 125 && (x > 0 || std::rint(y) == y); }, step);
  return differ != 0;
}
