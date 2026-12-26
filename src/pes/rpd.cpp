#include "pes/rpd.hpp"

#include <cstring>

#include "pes/fpk.hpp"
#include "pes/strcode.hpp"

namespace pes {
namespace {

constexpr uint32_t kVersion = 3, kFirstEntry = 0x20, kEntryBytes = 32, kBlockBytes = 16;

// BC6H holds 16 bytes for each block of 4x4 texels.
size_t FaceBytes(int size) {
  size_t bytes = 0;
  for (; size >= 4; size /= 2) bytes += size_t(size / 4) * size_t(size / 4) * kBlockBytes;
  return bytes;
}

template <class T>
T At(std::span<const uint8_t> b, size_t offset) {
  T v;
  std::memcpy(&v, b.data() + offset, sizeof v);
  return v;
}

}  // namespace

uint64_t ProbeKey(std::string_view name) { return StrCode64(name) & 0xFFFFFFFFFFFFull; }

const ProbeCube* ProbeCubes::Find(std::string_view probe, std::string_view span) const {
  const uint64_t p = ProbeKey(probe), s = ProbeKey(span);
  for (const ProbeCube& c : cubes)
    if (c.probe == p && c.state == s) return &c;
  return nullptr;
}

std::span<const uint8_t> ProbeCubes::Face(const ProbeCube& cube, int face) const {
  return file.subspan(cube.offset + size_t(face) * FaceBytes(cube.size), FaceBytes(cube.size));
}

ProbeCubes ParseProbeCubes(std::span<const uint8_t> fpk, std::string* error) {
  ProbeCubes out;
  const auto pack = FpkArchive::Parse(fpk, error);
  if (!pack) return out;
  for (const FpkEntry& e : pack->entries) {
    if (!e.path.ends_with(".rpd")) continue;
    const auto rpd = fpk.subspan(e.offset, e.size);
    if (rpd.size() < kFirstEntry || At<uint32_t>(rpd, 0) != kVersion) break;
    const uint32_t count = At<uint32_t>(rpd, 12);
    if (count > (rpd.size() - kFirstEntry) / kEntryBytes) break;
    for (uint32_t i = 0; i < count; ++i) {
      const size_t at = kFirstEntry + size_t(i) * kEntryBytes;
      ProbeCube c;
      c.probe = At<uint64_t>(rpd, at);
      c.size = int(At<uint32_t>(rpd, at + 8));
      c.offset = At<uint32_t>(rpd, at + 20);
      c.state = At<uint64_t>(rpd, at + 24);
      if (c.size < 4 || c.size > 4096 || c.offset > rpd.size() || 6 * FaceBytes(c.size) > rpd.size() - c.offset) {
        *error = e.path + ": a cubemap outside the file";
        return {};
      }
      out.cubes.push_back(c);
    }
    out.file = rpd;
    return out;
  }
  *error = "no readable .rpd in the light pack";
  return out;
}

}  // namespace pes
