// Between PES's match and give.hpp (0x14050A4A0, 0x140509F60, 0x14050A210, 0x140509890).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "give.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A30) X(140A48A10) X(140A71520) X(141E5D4C0) X(141E532E0) X(140A4EE60) X(140507740) X(14043A0A0) X(140A4DCC0) X(140A62180)          \
  X(140A3E8A0) X(140A3E150) X(140A3C050) X(140A6BD60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::keeper_give;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kThrowFrame = 0x108, kLongFrame = 0xD8, kPuntFrame = 0xB8, kFieldManFrame = 0x48;  // PES's stacks
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kPlayersField = 0x2AA8;
constexpr uint64_t kTurnMan = 0x04, kTurnSettings = 0x30, kTurnMatch = 0x38, kMatchAnalysis = 0x18, kMatchTeams = 0xE0;
constexpr uint64_t kTeamDirection = 0x254, kTeamSwitch255 = 0x255, kTeamSwitchB8A2 = 0xB8A2;  // OPEN: the two switches
constexpr uint64_t kAnalysisLists = 0x228D4, kAnalysisHeadings = 0x16A8, kAnalysisAim = 0x2482C;
constexpr uint64_t kStatePeriod = 0x1168, kStatePlay = 0x116C, kStateFrame = 0x119C, kStateTaker = 0x1558, kStateTakesPart = 0x1748;
constexpr uint64_t kFieldBoxLine = 0x18;
constexpr uint64_t kSettingsLongWorth = 0x50, kSettingsPuntWorth = 0x58, kSettingsPuntMost = 0x5C, kSettingsPuntLeast = 0x60,
                   kSettingsLongMost = 0x64, kSettingsLongLeast = 0x68, kSettingsThrowMost = 0x6C, kSettingsThrowLeast = 0x70;

class Base {
 protected:
  explicit Base(PesState& s) : s_(s) {}
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  PesState& s_;
};

class Giver : Base {
 public:
  Giver(PesState& s, uint64_t turn)
      : Base(s), turn_(turn), me_(At<int32_t>(turn + kTurnMan)), side_(me_ >= 11 && me_ < 22 ? 1 : 0) {}

  void LooksUp() {
    match_ = At<uint64_t>(turn_ + kTurnMatch);
    analysis_ = At<uint64_t>(match_ + kMatchAnalysis);
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(side_));
    forward_ = Ask<float>(pes_fn_140A71520, analysis_, uint32_t(At<uint8_t>(team + kTeamDirection)));
    settings_ = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(turn_ + kTurnSettings), 47u);
    state_ = At<uint64_t>(Players() + kPlayersMatch);
  }
  // The long throw asks this between its settings and the match's state.
  bool SideStateIsOne() { return Ask<int>(pes_fn_140A62180, At<uint64_t>(turn_ + kTurnMatch), uint32_t(side_), 1u) == 1; }

  float ThrowLeast() const { return Setting(kSettingsThrowLeast); }
  float ThrowMost() const { return Setting(kSettingsThrowMost); }
  float LongLeast() const { return Setting(kSettingsLongLeast); }
  float LongMost() const { return Setting(kSettingsLongMost); }
  float LongWorthAtLeast() const { return Setting(kSettingsLongWorth); }
  float PuntLeast() const { return Setting(kSettingsPuntLeast); }
  float PuntMost() const { return Setting(kSettingsPuntMost); }
  float PuntWorthAtLeast() const { return Setting(kSettingsPuntWorth); }

  int ManAt(int i) const { return At<int32_t>(Entry(i)); }
  float FarSquared(int i) const { return At<float>(Entry(i) + 4); }
  bool TakesPart(int man) const { return At<uint8_t>(state_ + kStateTakesPart + man) != 0; }
  bool InPlay() const { return At<int32_t>(state_ + kStatePlay) == 1; }
  float Worth(int man) { return Ask<float>(pes_fn_140A4DCC0, match_, uint32_t(side_ ^ 1), uint32_t(man)); }
  float TurnedAway(int man) {
    const uint64_t mine = analysis_ + kAnalysisLists + (me_ < 22 ? int64_t(me_) * 88 : 0);
    return std::fabs(Ask<float>(pes_fn_14043A0A0, At<float>(mine + kAnalysisHeadings + man * 4), forward_));
  }
  // Half a second on, their man nearest to where he will be is near it, and their first man is near too.
  bool IsCutOut(int man, const Numbers& n) {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man));
    const Spot spot = HalfASecondOn(his);
    const uint32_t them = Ask<uint32_t>(pes_fn_140A4EE60, match_, uint32_t(side_ ^ 1), spot.x, spot.z, 0u);
    if (them > 21) return false;
    const Spot theirs = HalfASecondOn(Ask<uint64_t>(pes_fn_140A48A10, Players(), them));
    const float x = spot.x - theirs.x, z = spot.z - theirs.z;
    if (n.cut_out_within_m2 > z * z + x * x) return true;
    const uint64_t list = Ask<uint64_t>(pes_fn_140507740, analysis_, uint32_t(me_));
    return n.free_room_m2 > At<float>(list + uint64_t(side_ ^ 1) * 88 + 4);
  }

 private:
  struct Spot {
    float x, z;
  };
  Spot HalfASecondOn(uint64_t motion) {
    const float ticks = float(uint64_t(Ask<uint32_t>(pes_fn_141E532E0) >> 1));
    return {ticks * At<float>(motion + 0x574) + At<float>(motion + 0x55C), ticks * At<float>(motion + 0x57C) + At<float>(motion + 0x564)};
  }
  float Setting(uint64_t offset) const { return At<float>(settings_ + offset); }
  uint64_t Entry(int i) const {
    const int64_t man = me_ < 22 ? me_ : 0;
    return analysis_ + kAnalysisLists + (man + 7) * 200 + uint64_t(side_ * 11 + i) * 8;
  }

  const uint64_t turn_;
  const int me_, side_;
  uint64_t match_ = 0, analysis_ = 0, settings_ = 0, state_ = 0;
  float forward_ = 0;
};

class FieldMan : Base {
 public:
  FieldMan(PesState& s, uint64_t match, uint32_t side) : Base(s), match_(match), side_(side) {}

  void LooksUp() {
    Ask<void>(pes_fn_140A3E8A0, At<uint64_t>(match_ + kMatchTeams), side_);
    const uint64_t players = Players();
    analysis_ = At<uint64_t>(match_ + kMatchAnalysis);
    state_ = At<uint64_t>(players + kPlayersMatch);
    direction_ = At<int8_t>(Team() + kTeamDirection);
    box_line_ = At<float>(At<uint64_t>(Players() + kPlayersField) + kFieldBoxLine);
    play_ = At<uint32_t>(state_ + kStatePlay);
  }
  uint32_t Play() const { return play_; }
  uint32_t Taker() const { return At<uint32_t>(state_ + kStateTaker); }
  uint32_t Side() const { return side_; }
  bool HeldByThisSide() { return At<uint32_t>(Possession() + 0x18) == 4 && At<uint32_t>(Possession() + 0x14) == side_; }
  float SinceRestart() const { return float(uint64_t(At<uint32_t>(state_ + kStateFrame))); }
  float TicksPerSecondWhole() { return float(uint64_t(Ask<uint32_t>(pes_fn_141E532E0))); }
  bool SideSwitch() { return At<uint8_t>(Team() + kTeamSwitch255) != 0; }
  bool AimBeyondTheBox() const { return !(float(direction_) * At<float>(analysis_ + kAnalysisAim) <= box_line_); }
  bool PeriodIs3() const { return At<uint32_t>(state_ + kStatePeriod) == 3; }
  uint32_t Clock() {
    return Ask<uint32_t>(pes_fn_140A6BD60, Ask<uint64_t>(pes_fn_140A3C050, state_ + kStatePeriod));
  }
  bool LateSwitch() { return At<uint8_t>(Team() + kTeamSwitchB8A2) != 0; }

 private:
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Players(), side_); }
  uint64_t Possession() { return Ask<uint64_t>(pes_fn_140A3E150, At<uint64_t>(match_ + kMatchTeams), 5u, 0u); }

  const uint64_t match_;
  const uint32_t side_;
  uint64_t analysis_ = 0, state_ = 0;
  float box_line_ = 0;
  uint32_t play_ = 0;
  int8_t direction_ = 0;
};

// (his turn) -> the man, or 255
template <uint64_t kFrame, typename Choose>
void Give(PesState& s, const Choose& choose) {
  const uint64_t entry = s.gpr[RSP];
  Giver he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t man = choose(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}
void ThrowTo(PesState& s) {
  Give<kThrowFrame>(s, [](Giver& he) { return ManForTheThrow(he); });
}
void LongThrowTo(PesState& s) {
  Give<kLongFrame>(s, [](Giver& he) { return ManForTheLongThrow(he); });
}
void LowPuntTo(PesState& s) {
  Give<kPuntFrame>(s, [](Giver& he) { return ManForTheLowPunt(he); });
}

// (the match, the side) -> whether its goalkeeper takes a field man's order
void ActsAsFieldMan(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  FieldMan he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFieldManFrame;
  const bool does = PlaysAsFieldMan(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = does;
}

}  // namespace

PES_REPLACE_ANSWERS(14050A4A0, ThrowTo, 4)
PES_REPLACE_ANSWERS(140509F60, LongThrowTo, 4)
PES_REPLACE_ANSWERS(14050A210, LowPuntTo, 4)
PES_REPLACE_ANSWERS(140509890, ActsAsFieldMan, 1)
