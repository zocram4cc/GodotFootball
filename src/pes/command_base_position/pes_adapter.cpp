// Between PES's match and base_position.hpp: the maker of BASE_POSITION's command (0x140A39A80).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "base_position.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A63940) X(140A3A690) X(141E53520) X(140A6E3F0) X(140A3E190) X(1405141F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kMakerStage = 0x30, kMakerSecondCount = 0x34, kMakerStoppageNoted = 0x38, kMakerFreeKickNote = 0x39;
// The match's: its play, the restart, three numbers of which little is known (OPEN), and whom a free kick's note is about.
constexpr uint64_t kMatchPlay = 0x116C, kMatchRestart = 0x1554, kMatchFirstCountMode = 0x1544, kMatchFirstCount = 0x1548,
                   kMatchSecondCount = 0x154C, kMatchFreeKickAbout = 0x1588;
constexpr int kGoesOn = 1, kStopped = 3, kFreeKick = 5;
constexpr uint64_t kClipMotion = 0x01, kEventKind = 0x1C;

class Man {
 public:
  Man(PesState& s, uint64_t maker, uint64_t turn, uint64_t told, uint64_t action)
      : s_(s), maker_(maker), turn_(turn), told_(told), action_(action), events_(At<uint64_t>(At<uint64_t>(turn + 0x38) + kTeamsBallEvents)),
        match_(At<uint64_t>(Main() + kMainMatch)), clip_(Ask<uint64_t>(pes_fn_140A48910, Main(), At<uint32_t>(turn + 4))) {}

  bool IsInPlay() const { return At<int32_t>(match_ + kMatchPlay) == kGoesOn; }
  bool IsAtAStoppage() const { return At<int32_t>(match_ + kMatchPlay) == kStopped; }
  bool IsAFreeKick() const { return At<int32_t>(match_ + kMatchRestart) == kFreeKick; }
  void NoteTheFreeKick() { At<uint8_t>(maker_ + kMakerFreeKickNote) = Ask<uint8_t>(pes_fn_140A63940, At<uint32_t>(match_ + kMatchFreeKickAbout)); }
  bool PassesTheRestartCheck() { return Ask<bool>(pes_fn_140A3A690, turn_); }                  // OPEN what it tests
  bool HasATask() { return Ask<uint32_t>(pes_fn_141E53520, At<uint32_t>(turn_ + 4)) != 0; }  // INF
  bool WasAtAStoppage() const { return At<uint8_t>(maker_ + kMakerStoppageNoted) != 0; }
  void NoteTheStoppage() { At<uint8_t>(maker_ + kMakerStoppageNoted) = 1; }
  bool TheFreeKickNoteIsSet() const { return At<uint8_t>(maker_ + kMakerFreeKickNote) != 0; }
  int Stage() const { return At<int32_t>(maker_ + kMakerStage); }
  void SetStage(int stage) { At<int32_t>(maker_ + kMakerStage) = stage; }
  bool BothCountsAreZero() const { return At<int32_t>(match_ + kMatchFirstCount) == 0 && At<int32_t>(match_ + kMatchSecondCount) == 0; }
  bool FirstCountModeIsOne() const { return At<int32_t>(match_ + kMatchFirstCountMode) == 1; }
  bool SecondCountWasZero() const { return At<int32_t>(maker_ + kMakerSecondCount) == 0; }
  bool LastEventKindIsNone() { return At<int32_t>(Ask<uint64_t>(pes_fn_140A3E190, events_, 0) + kEventKind) == 0; }
  bool IsInTheMotionThatStartsIt() { return Ask<bool>(pes_fn_140A6E3F0, int(At<int8_t>(clip_ + kClipMotion))); }  // INF
  void MakeTheSharedCommand() { CallFromPesFrame(s_, pes_fn_1405141F0, maker_, turn_, told_, action_); }
  void NoteTheSecondCount() { At<int32_t>(maker_ + kMakerSecondCount) = At<int32_t>(match_ + kMatchSecondCount); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t maker_, turn_, told_, action_, events_, match_, clip_;
};

// (the maker, his turn, what he is told, the action)
void MakeBasePosition(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t maker = s.gpr[RCX], turn = s.gpr[RDX], told = s.gpr[R8], action = s.gpr[R9];
  s.gpr[RSP] = entry - kFrame;
  Man he(s, maker, turn, told, action);
  pes::command_base_position::MakeTheCommandOfBasePosition(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140A39A80, MakeBasePosition, {s.gpr[RCX] + kMakerStage, 0x0C}, {s.gpr[R8], 0x1A00})
