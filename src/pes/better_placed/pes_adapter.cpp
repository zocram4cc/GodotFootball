// Is one man better placed than another (0x14052DD90), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A4DB20) X(141E5D4C0) X(140A48A10) X(140439E50) X(140A71260) X(14052C440) X(140A63950) X(14052E310) X(14052C2A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::better_placed::kNumbers;
using pes::better_placed::OffTheLine;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrameBytes = 0x128, kFifthArgument = 0x28;
constexpr uint64_t kNotedSlot = 0x08, kHeadingSlot = 0x10, kForwardSlot = 0x18, kSideSlot = 0x20;
constexpr uint64_t kContextMatchAi = 0x0, kContextRegistry = 0x8, kContextSide = 0x10;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kTeamManNotes = 0x87D0, kTeamCount = 0xB8A4, kTeamManFlags = 0xB88C, kMarginOfObject = 0xE0;
constexpr uint64_t kPitch = 0x2AA8, kPitchFarEnd = 0x0, kPitchWideBeyond = 0x1C;
constexpr uint64_t kMatchOfMain = 0x270, kMatchUnknown116C = 0x116C, kMatchPhase = 0x1554, kMatchManIsIn = 0x1748;

class Question {
 public:
  // noted: an int a man of the team. first: the man the place is for; second: who would take it; present: who has it.
  Question(PesState& s, uint64_t noted, uint64_t context, uint32_t first, uint32_t second, uint32_t present)
      : s_(s), noted_(noted), context_(context), first_(first), second_(second), present_(present) {}

  bool Better() {
    const uint32_t side = At<uint32_t>(context_ + kContextSide);
    const uint8_t forward = At<uint8_t>(Team(side) + kTeamForward);
    // PES keeps these in its caller's argument slots, the line in the place of the fifth argument (already read).
    const uint64_t entry = s_.gpr[RSP] + kFrameBytes;
    At<uint64_t>(entry + kNotedSlot) = noted_;
    At<uint32_t>(entry + kSideSlot) = side;
    At<uint8_t>(entry + kForwardSlot) = forward;
    Ask(pes_fn_140A4DB20, entry + kHeadingSlot, forward);
    const uint64_t margins = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(context_ + kContextRegistry), kNumbers.registry_object);
    const uint64_t present_body = Body(present_);
    const uint64_t second_body = Body(second_);
    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    const uint64_t team = Team(side);
    Body(first_);
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(context_ + kContextMatchAi) + kAnalysisOfMatchAi);
    const Vec3 ball = At<Vec3>(analysis + kAnalysisBall);
    const float present_across = At<float>(present_body + kBodyPlace + 8);
    Vec3 own_goal{};
    own_goal.x = At<float>(pitch + kPitchFarEnd);
    if (forward != 0xFF) own_goal.x = -own_goal.x;
    Ask(pes_fn_140439E50, entry + kFifthArgument, AddressOf(ball), AddressOf(own_goal));
    const float line = At<float>(entry + kFifthArgument);

    const uint8_t their_way = uint8_t(0 - forward);
    const float second_off =
        OffTheLine(At<float>(Ask<uint64_t>(pes_fn_140A71260, analysis, their_way) + 4 * int64_t(int32_t(second_))), line);
    const float present_off =
        OffTheLine(At<float>(Ask<uint64_t>(pes_fn_140A71260, analysis, their_way) + 4 * int64_t(int32_t(present_))), line);
    Ask(pes_fn_14052C440, context_, present_);

    const uint32_t first_slot = first_ < uint32_t(kPlayers) ? first_ % kTeamSize : 0;
    const uint32_t present_slot = present_ < uint32_t(kPlayers) ? present_ % kTeamSize : 0;
    const int32_t noted_for_present = At<int32_t>(noted_ + 4 * present_slot);
    const bool rule = uint8_t(Ask<uint32_t>(pes_fn_140A63950, At<uint64_t>(context_ + kContextMatchAi), side, kNumbers.rule_asked, 255)) != 0;
    const bool careful = Careful(rule, Team(side));
    const int32_t note = At<int32_t>(team + kTeamManNotes + 8 * first_slot);

    float held = 0.0f, held_angle = 0.0f;
    if (first_ == uint32_t(noted_for_present)) held = kNumbers.held_back_m, held_angle = kNumbers.held_angle_deg;
    if (!(second_off + At<float>(margins + kMarginOfObject) > held_angle + present_off)) return false;

    const float way = float(int8_t(forward));
    const float second_along = way * At<float>(second_body + kBodyPlace), present_along = way * At<float>(present_body + kBodyPlace);
    if (!(second_along > present_along - (held + kNumbers.behind_allowed_m))) return false;
    const float second_out = std::fabs(At<float>(second_body + kBodyPlace + 8));
    const float present_out = std::fabs(At<float>(present_body + kBodyPlace + 8));
    if (!((second_out - present_out) * kNumbers.width_share + (second_along - present_along) > 0.0f)) return false;

    const float inside = At<float>(pitch + kPitchWideBeyond) - kNumbers.wide_margin_m;
    if (!(inside + held > std::fabs(present_across))) {
      if (!(second_out > inside - held)) return false;
      if (AskSecond()) return false;
    }
    if (AskSecond() && careful && note == 0) return false;
    if (Ask<bool>(pes_fn_14052E310, noted_, context_, first_, present_, second_)) return false;
    if (!AskSecond()) return true;
    if (Ask<bool>(pes_fn_14052C2A0, context_, first_, second_)) return true;

    const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = side * kTeamSize + i;
      if (mate >= uint32_t(kPlayers) || !At<uint8_t>(match + kMatchManIsIn + mate) || mate == first_) continue;
      if (At<uint16_t>(team + kTeamManFlags + 2 * i) != 0) return false;
    }
    return true;
  }

 private:
  bool Careful(bool rule, uint64_t team) {
    int32_t count = At<int32_t>(team + kTeamCount);
    const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
    if (At<int32_t>(match + kMatchUnknown116C) != 1 && At<int32_t>(match + kMatchPhase) == kNumbers.match_phase_keeping) {
      if (count > 2) return rule;
      if (count < 0) count = 0;
    }
    return uint8_t(count) >= kNumbers.caution_from || rule;
  }

  bool AskSecond() { return Ask<bool>(pes_fn_14052C440, context_, second_); }
  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }
  uint64_t Team(uint32_t side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }

  PesState& s_;
  const uint64_t noted_, context_;
  const uint32_t first_, second_, present_;
};

// (the notes, what the manager handed out, the first man, the second, the present one) -> true: the second is the better placed
void IsBetterPlaced(PesState& s) {
  const uint64_t noted = s.gpr[RCX], context = s.gpr[RDX];
  const uint32_t first = uint32_t(s.gpr[R8]), second = uint32_t(s.gpr[R9]);
  const uint32_t present = At<uint32_t>(s.gpr[RSP] + kFifthArgument);
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = Question(s, noted, context, first, second, present).Better();
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14052DD90, IsBetterPlaced, 1, {s.gpr[RSP] + kNotedSlot, 8}, {s.gpr[RSP] + kHeadingSlot, 4}, {s.gpr[RSP] + kForwardSlot, 1},
                    {s.gpr[RSP] + kSideSlot, 4}, {s.gpr[RSP] + kFifthArgument, 4})
