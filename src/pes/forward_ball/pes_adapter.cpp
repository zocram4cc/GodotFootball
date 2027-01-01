// Between PES's match and coming.hpp (0x1405A4B90).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "coming.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A627E0) X(140A48A30) X(140A3E190) X(140A62EA0) X(141E532E0) X(140A6CBD0) X(140A4F210) X(140439E50) X(140A48910) X(140A489F0)          \
  X(140A48A10) X(140A510F0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x88;  // PES's stack below its caller's
constexpr uint64_t kPoint = 0x20, kForwardWay = 0x90, kWay = 0xA0;  // lent to callees; the last two lie in the caller's room
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kPlayersMatch = 0x270, kPlayersField = 0x2AA8, kStateFrame = 0x1198;
constexpr uint64_t kMatchAnalysis = 0x18, kMatchTeams = 0xE0, kAnalysisAim = 0x2482C, kAnalysisExpected = 0x2483C;
constexpr uint64_t kTeamManOfNote = 0x78, kTeamDirection = 0x254, kTeamState = 0xA50C;
constexpr uint64_t kEventType = 0x00, kEventWho = 0x04, kEventFrame = 0x10, kEventVector = 0x50;
constexpr uint64_t kClipMotion = 0x01, kBodyPartner = 0x1C, kMotionPosition = 0x55C, kFieldBoxLine = 0x18;

struct Vec {
  float x, y, z;
};

class Ball {
 public:
  Ball(PesState& s, uint64_t match, uint32_t side, uint64_t stack)
      : s_(s), match_(match), side_(side), stack_(stack), analysis_(0) {}

  int HolderOrExpected() {
    const uint32_t holder = Ask<uint32_t>(pes_fn_140A627E0, match_, 0u);
    analysis_ = At<uint64_t>(match_ + kMatchAnalysis);
    return holder <= 21 ? int(holder) : At<int32_t>(analysis_ + kAnalysisExpected);
  }
  int ManOfNote() { return At<int32_t>(Team(side_) + kTeamManOfNote); }
  uint32_t LooksUpTheSides() {
    direction_ = At<uint8_t>(Team(side_) + kTeamDirection);
    const uint32_t other = side_ == 0 ? 1 : 0;
    return At<uint32_t>(Team(other) + kTeamState);
  }
  float Forward() const { return float(int8_t(direction_)); }
  float AimX() const { return At<Vec>(analysis_ + kAnalysisAim).x; }
  float AimZ() const { return At<Vec>(analysis_ + kAnalysisAim).z; }
  float BoxLine() const { return At<float>(At<uint64_t>(Players() + kPlayersField) + kFieldBoxLine); }

  // The kick of the event record; another of the two records if the man is the one it names.
  bool FindsTheKick(int man, const pes::forward_ball::Numbers& n) {
    const uint64_t teams = At<uint64_t>(match_ + kMatchTeams);
    const uint64_t first = Ask<uint64_t>(pes_fn_140A3E190, teams, 0u);
    const int32_t named = Ask<int32_t>(pes_fn_140A62EA0, match_, At<uint64_t>(first + kEventWho));
    kick_ = Ask<uint64_t>(pes_fn_140A3E190, teams, uint32_t(named == man ? 1 : 0));
    return At<int32_t>(kick_ + kEventType) == n.kick_event;
  }
  int32_t TicksSinceTheKick() const {
    const uint64_t state = At<uint64_t>(Players() + kPlayersMatch);
    const float ago = float(int32_t(At<uint32_t>(state + kStateFrame) - At<uint32_t>(kick_ + kEventFrame)));
    return int32_t(uint32_t(int64_t(std::fabs(ago))));
  }
  uint32_t TicksPerSecondWhole() { return Ask<uint32_t>(pes_fn_141E532E0); }
  Vec KickedFrom() {
    Ask<void>(pes_fn_140A6CBD0, kick_ + kEventVector, stack_ + kPoint);
    return At<Vec>(stack_ + kPoint);
  }
  float WayFromTheKickToTheAim() { return Way(stack_ + kPoint, analysis_ + kAnalysisAim); }

  int ClipMotion(int man) {
    const uint64_t clip = Ask<uint64_t>(pes_fn_140A48910, Players(), uint32_t(man));
    return At<uint8_t>(clip + kClipMotion);
  }
  uint32_t Partner(int man) {
    return At<uint32_t>(Ask<uint64_t>(pes_fn_140A489F0, Players(), uint32_t(man)) + kBodyPartner);
  }
  void LooksAtThePartner(uint32_t partner) { his_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), partner) + kMotionPosition; }
  int AsksAboutHisPlace(uint32_t state) { return Ask<int32_t>(pes_fn_140A510F0, match_, side_, his_, state); }
  float PartnerX() const { return At<Vec>(his_).x; }
  float PartnerZ() const { return At<Vec>(his_).z; }
  float SquaredFromTheBall() {
    ball_ = Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Players() + kPlayersBall));
    const float x = At<Vec>(ball_).x - At<Vec>(his_).x, z = At<Vec>(ball_).z - At<Vec>(his_).z;
    return z * z + x * x;
  }
  float WayFromTheBallToHim() { return Way(ball_, his_); }

  // How far `way` (what 0x140439E50 answered) turns from the side's forward.
  float TurnedFromForward(float way) {
    if (0.0f > way) way += 360.0f;
    else if (way >= 360.0f) way += -360.0f;
    way -= At<float>(stack_ + kForwardWay);
    if (std::fabs(way) > 180.0f) way -= (0.0f <= way ? 1.0f : -1.0f) * 360.0f;
    return std::fabs(way);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint64_t Team(uint32_t side) { return Ask<uint64_t>(pes_fn_140A48A30, Players(), side); }
  float Way(uint64_t from, uint64_t to) {
    Ask<void>(pes_fn_140A4F210, stack_ + kForwardWay, direction_);
    return At<float>(Ask<uint64_t>(pes_fn_140439E50, stack_ + kWay, from, to));
  }

  PesState& s_;
  const uint64_t match_;
  const uint32_t side_;
  const uint64_t stack_;
  uint64_t analysis_, kick_ = 0, his_ = 0, ball_ = 0;
  uint32_t direction_ = 0;
};

// (the match, the side) -> yes or no
void IsAForwardBallComing(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Ball ball(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const bool coming = pes::forward_ball::IsComingForward(ball);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = coming;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A4B90, IsAForwardBallComing, 1)
