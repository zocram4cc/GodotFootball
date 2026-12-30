// Who referees a match: PES's own draw (0x141551080), made before every match, and the men asked for in its place.
#pragma once

#include <array>
#include <cstdint>

namespace pes {

inline constexpr uint32_t kOfficialCount = 35;    // RefereeAppearance.bin has 1 to 35
inline constexpr uint32_t kRandomOfficial = 0;
inline constexpr int kOfficialsDrawn = 5;         // the referee, his two assistants, and two more for the scenes
using OfficialsOfMatch = std::array<uint32_t, kOfficialsDrawn>;

// PES's draw for a match outside its own competitions: 25 of the 35 (never 11 to 15, never 26 to 30), shuffled, the first five. `state` is its generator's.
using GeneratorState = std::array<uint32_t, 4>;
OfficialsOfMatch DrawOfficials(const GeneratorState& state);

// A match's officials: the men asked for (kRandomOfficial: drawn) in their places. The state is made from the match's seed. A drawn man who was asked for elsewhere gives way to the next in the shuffle.
OfficialsOfMatch ChooseOfficials(uint64_t seed, const std::array<uint32_t, 3>& asked);

}  // namespace pes
