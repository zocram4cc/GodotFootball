// Between PES's match and watched.hpp (0x142120BD0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "watched.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A10) X(140A92D40) X(140474C40) X(14043A020) X(140A714A0) X(140A62690) X(140A8F890) X(14061E7C0) X(140A53DA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xA8;      // PES's stack below its caller's
constexpr uint64_t kFifthArg = 0x28;   // the man's number at entry; PES lends the same place to 0x140474C40
constexpr uint64_t kPlayers = 0x1436F3DC8, kMatchAnalysis = 0x18;
// What is asked: the man and his side's direction, the match, a noted place and the record of the way.
constexpr uint64_t kAskMan = 0x00, kAskMatch = 0x08, kAskPlace = 0x20, kAskRecord = 0x28;
constexpr uint64_t kManDirection = 0x14, kPlaceNoted = 0x40, kRecordLength = 0xB3C, kRecordCount = 0xB48;
constexpr uint64_t kListFlags = 0xB0, kListBytes = 88, kMotionPosition = 0x55C;

class Way {
 public:
  Way(PesState& s, uint64_t ask, uint64_t from, uint64_t to, uint32_t man, uint64_t slot)
      : s_(s), ask_(ask), from_(from), to_(to), slot_(slot), side_(int(man) >= 11 && int(man) < 22 ? 1 : 0) {}

  float WayDeg() {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    match_ = At<uint64_t>(ask_ + kAskMatch);
    analysis_ = At<uint64_t>(match_ + kMatchAnalysis);
    me_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), At<uint32_t>(At<uint64_t>(ask_ + kAskMan)));
    const float bx = At<float>(to_), bz = At<float>(to_ + 8), ax = At<float>(from_), az = At<float>(from_ + 8);
    if (bz == az && bx == ax) return 0.0f;
    float radians = Ask<float>(pes_fn_140A92D40, bx - ax, bz - az);
    if (0.0f > radians) radians += kTurn;
    return radians * kDegrees;
  }
  float FacingOffDeg(float way) {
    const uint64_t noted = At<uint64_t>(ask_ + kAskPlace) + kPlaceNoted;
    const uint64_t to_noted = Ask<uint64_t>(pes_fn_140474C40, me_ + kMotionPosition, slot_, noted);
    return Ask<float>(pes_fn_14043A020, way, to_noted);
  }
  int32_t RecordCount() const { return At<int32_t>(Record() + kRecordCount); }
  float WayLength() const { return At<float>(Record() + kRecordLength); }
  bool TheirSideMayBeAsked(float listed_at_least) {
    other_ = side_ < 2 ? side_ ^ 1u : 0u;
    const uint64_t list = Ask<uint64_t>(pes_fn_140A714A0, analysis_, Direction());
    if (At<uint8_t>(list + kListFlags + other_) == 0) return true;
    const uint64_t again = Ask<uint64_t>(pes_fn_140A714A0, analysis_, Direction());
    return !(listed_at_least > At<float>(again + other_ * kListBytes + 4));
  }
  int TheirMan() {
    return Ask<int32_t>(pes_fn_140A62690, match_, side_ < 2 ? side_ ^ 1u : 0u);
  }
  float FromTheStartTo(int man) {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man));
    return Ask<float>(pes_fn_140A8F890, from_, his + kMotionPosition);
  }
  float Figure(int man) { return Ask<float>(pes_fn_14061E7C0, analysis_, Direction(), uint32_t(man)); }
  bool IsInTheCone(int man, float way, float cone_deg, float reach_m) {
    return Ask<bool>(pes_fn_140A53DA0, match_, uint32_t(man), from_, way, cone_deg, reach_m, 0.0f);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint64_t Record() const { return At<uint64_t>(ask_ + kAskRecord); }
  uint32_t Direction() const { return uint32_t(int32_t(At<float>(At<uint64_t>(ask_ + kAskMan) + kManDirection))); }

  PesState& s_;
  const uint64_t ask_, from_, to_, slot_;
  const uint32_t side_;
  uint32_t other_ = 0;
  uint64_t match_ = 0, analysis_ = 0, me_ = 0;
};

// (not read, what is asked, the start, the end, the man) -> yes or no
void IsTheWayWatched(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Way way(s, s.gpr[RDX], s.gpr[R8], s.gpr[R9], At<uint32_t>(entry + kFifthArg), entry + kFifthArg);
  s.gpr[RSP] = entry - kFrame;
  const bool watched = pes::way_watched::IsWatched(way);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = watched;
}

}  // namespace

PES_REPLACE_ANSWERS(142120BD0, IsTheWayWatched, 1)
