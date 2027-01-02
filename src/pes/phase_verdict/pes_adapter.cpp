// Between PES's match and verdict.hpp (0x1405BB1E0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "verdict.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A53F90) X(140A48A30) X(140A3E940) X(141E532D0) X(141E532E0) X(140A627E0) X(140A48A10) X(140A54130)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x78;      // PES's stack below its caller's
constexpr uint64_t kAnswerRoom = 0x08;  // in the caller's room, lent to 0x140A53F90
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kAskMan = 0x04, kAskMatch = 0x38;
constexpr uint64_t kMatchAnalysis = 0x18, kMatchTeams = 0xE0, kAnalysisAimX = 0x2482C;
constexpr uint64_t kSettingShort = 0x14, kSettingLong = 0x34, kSettingEarly = 0x4C;
constexpr uint64_t kEventKind = 0x00, kEventType = 0x18, kStateSinceRestart = 0x119C, kStatePossessed = 0x11A0;
constexpr uint64_t kTeamDirection = 0x254, kTeamSwitch255 = 0x255, kTeamPlaceFlags = 0x4C00;
constexpr uint64_t kMotionX = 0x55C, kMotionAction = 0x5D0;

class Asker {
 public:
  Asker(PesState& s, uint64_t ask, uint64_t settings, uint64_t room)
      : s_(s), ask_(ask), settings_(settings), room_(room), match_(At<uint64_t>(ask + kAskMatch)) {}

  bool IsSettledAlready() {
    At<uint32_t>(room_) = 255;
    return Ask<bool>(pes_fn_140A53F90, match_, room_);
  }
  void LooksUpHisSide() {
    man_ = At<int32_t>(ask_ + kAskMan);
    side_ = man_ >= 11 && man_ < 22 ? 1 : 0;
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(side_));
  }
  uint64_t Event(uint32_t which) { return Ask<uint64_t>(pes_fn_140A3E940, At<uint64_t>(match_ + kMatchTeams), which); }
  uint32_t EventKind(uint64_t event) const { return At<uint32_t>(event + kEventKind); }
  uint32_t EventType(uint64_t event) const { return At<uint32_t>(event + kEventType); }
  void AsksTheRate() { Ask<void>(pes_fn_141E532D0); }
  void AsksTheWholeRate() { Ask<void>(pes_fn_141E532E0); }
  float SettingShort() const { return At<float>(settings_ + kSettingShort); }
  float SettingLong() const { return At<float>(settings_ + kSettingLong); }
  float SettingEarly() const { return At<float>(settings_ + kSettingEarly); }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  uint32_t SinceRestart() const { return At<uint32_t>(State() + kStateSinceRestart); }
  uint32_t Possessed() const { return At<uint32_t>(State() + kStatePossessed); }
  int Holder() { return Ask<int32_t>(pes_fn_140A627E0, match_, 0u); }
  float Direction() const { return float(At<int8_t>(team_ + kTeamDirection)); }
  int FirstOfHisSide() const { return side_ * 11; }
  float BeyondTheAim(int mate) {
    const uint64_t motion = Motion(mate);
    return At<float>(motion + kMotionX) - At<float>(At<uint64_t>(match_ + kMatchAnalysis) + kAnalysisAimX);
  }
  int HisAction() { return At<int32_t>(Motion(man_) + kMotionAction); }
  bool Asks(int what) { return Ask<bool>(pes_fn_140A54130, match_, uint32_t(man_), uint32_t(what)); }
  bool TeamSwitch255() const { return At<uint8_t>(team_ + kTeamSwitch255) != 0; }
  uint32_t PlaceFlag() const {
    const int place = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    return At<uint32_t>(team_ + kTeamPlaceFlags + int64_t(place) * 4);
  }
  bool IsOfHisSide(int holder) const { return (holder >= 11 ? 1 : 0) == side_; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  static uint64_t State() { return At<uint64_t>(Players() + kPlayersMatch); }
  uint64_t Motion(int man) { return Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man)); }

  PesState& s_;
  const uint64_t ask_, settings_, room_, match_;
  int man_ = 0, side_ = 0;
  uint64_t team_ = 0;
};

// (the asker: his number at +4, the match at +0x38; his settings) -> 0 to 3
void PhaseVerdict(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Asker he(s, s.gpr[RCX], s.gpr[RDX], entry + kAnswerRoom);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t verdict = pes::phase_verdict::Verdict(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = verdict;
}

}  // namespace

PES_REPLACE_ANSWERS(1405BB1E0, PhaseVerdict, 4)
