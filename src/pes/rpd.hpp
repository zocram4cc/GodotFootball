#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// A stadium's baked reflection probes (light_stNNN_a{f,r}.fpk, *.rpd; docs/re/pes-re-lighting.md Part B §9): a cubemap for
// each probe of the light rig and each of its time spans, BC6H unsigned, faces +X -X +Y -Y +Z -Z with their mips down to 4x4.
namespace pes {

struct ProbeCube {
  uint64_t probe = 0, state = 0;  // ProbeKey of the probe's and of the time span's name
  int size = 0;                   // a face's width
  size_t offset = 0;              // the first face's mip chain, in the file
};

struct ProbeCubes {
  std::vector<ProbeCube> cubes;
  std::span<const uint8_t> file;
  const ProbeCube* Find(std::string_view probe, std::string_view span) const;
  // Face 0 to 5 of a cube with its mips, down to 4x4.
  std::span<const uint8_t> Face(const ProbeCube& cube, int face) const;
};

uint64_t ProbeKey(std::string_view name);
// The .rpd inside a light pack; empty (and `error` set) when the pack has none that reads.
ProbeCubes ParseProbeCubes(std::span<const uint8_t> fpk, std::string* error);

}  // namespace pes
