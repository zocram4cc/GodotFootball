// Between PES's match and high_ball.hpp: the thought of playing a high ball first time (0x142129BE0).
#include <cstdint>
#include <cstring>

#include <bit>
#include <cmath>

#include "../angles.hpp"

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "high_ball.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A48910) X(140A489F0) X(14124DAD0) X(140A6E5E0) X(140A4EE40) X(140A76240) X(140A8F890) X(1406997A0) \
  X(140507740) X(142118D20) X(142118C90) X(140587E70) X(141E532E0) X(141E532D0) X(140458740) X(14043A0A0) X(140A58320) X(140477130) \
  X(140439F90) X(140A8F7C0) X(1421085B0) X(141587AA0) X(14063D2F0) X(1421B7D40) X(142128C10) X(142124950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

using namespace pes::carrier_high_ball;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x1D8;  // PES's stack below its caller's: what it calls runs there
// What PES lends to its callees lies on its stack, at these places below its caller's stack pointer.
constexpr uint64_t kBearing = 0x168, kLaneBearing = 0x160, kFrom = 0x158, kPlace = 0x148, kPlaceAtTheBall = 0x128, kFound = 0x108;
constexpr uint64_t kClipMotion = 0x01, kCardHeightCm = 0x31, kTeamHeading = 0x250, kTeamPositions = 0x4C00;
constexpr int kGoalkeeper = 0;
constexpr uint64_t kAnalysisNearestOpponent = 0x22E4C, kEachMan = 0xC8, kEachSide = 0x58;
constexpr int kToFeet = 0, kIntoSpace = 3;

struct Near {
  uint32_t player;
  float squared_distance;
};

class Volley {
 public:
  Volley(PesState& s, Answer& answer, const Thought& t, uint64_t t_at, uint64_t entry)
      : s_(s), answer_(answer), t_(t), t_at_(t_at), entry_(entry), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers),
        analysis_(At<uint64_t>(t.teams + kTeamsAnalysis)), clip_(Ask<uint64_t>(pes_fn_140A48910, Main(), me_)),
        team_(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_)) {
    std::memcpy(registers_, &s.xmm[6], sizeof(registers_));
  }
  ~Volley() { std::memcpy(&s_.xmm[6], registers_, sizeof(registers_)); }

  bool IsTrapping() { return Ask<bool>(pes_fn_140A6E5E0, int(At<int8_t>(clip_ + kClipMotion))); }
  bool MeetsTheBall() const { return t_.senses->meets_the_ball != 0; }

  bool IsTheBallAboveHisHead(const Numbers& n) {
    const uint64_t card = Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), me_));
    constexpr float kCentimetres = 100;
    Hold(7, kCentimetres);  // PES holds these in registers its callees save, here and below
    return t_.senses->ball.y > float(At<uint8_t>(card + kCardHeightCm)) / kCentimetres + n.above_his_height_m;
  }

  bool IsAnOpponentAtTheBall(float metres) {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint32_t opponent = Ask<uint32_t>(pes_fn_140A4EE40, t_.teams, other, AddressOf(t_.senses->ball), 0);
    if (!IsPlayer(opponent)) return false;
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), opponent);
    const uint64_t heading = Ask<uint64_t>(pes_fn_140A76240, his);
    const float ahead = Ask<float>(pes_fn_140A8F890, heading, AddressOf(t_.senses->ball));
    Hold(6, ahead);
    const float now = Ask<float>(pes_fn_140A8F890, his + kMotionPosition, AddressOf(t_.senses->ball));
    const float squared = metres * metres;
    return !(squared < ahead) && !(squared < now);
  }
  bool IsRuledOutByHisGoalView() { return Ask<bool>(pes_fn_1406997A0, t_.view + kViewGoal); }  // OPEN what it asks

  uint32_t NthMate(int nth) {
    if (list_ == 0) {
      Hold(6, -1), Hold(8, 900), Hold(9, 225), Hold(10, 0.5f), Hold(11, 9);
      list_ = Ask<uint64_t>(pes_fn_140507740, analysis_, me_);
    }
    return At<Near>(list_ + uint64_t(side_ * kTeamSize + nth) * sizeof(Near)).player;
  }
  bool IsAnotherMan(uint32_t mate) const { return IsPlayer(mate) && mate != me_; }
  static bool IsAMan(uint32_t player) { return IsPlayer(player); }
  bool IsGoalkeeper(uint32_t mate) {
    mate_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), mate);
    return At<int32_t>(team_ + kTeamPositions + 4 * (mate % kTeamSize)) == kGoalkeeper;
  }
  bool CanGetIt(uint32_t mate) { return Ask<uint32_t>(pes_fn_142118D20, t_.view + kViewPasses, mate % kTeamSize) == kCanGetIt; }
  bool HasAPassToHisFeet(uint32_t mate) { return At<PassTo>(Ask<uint64_t>(pes_fn_142118C90, t_.view + kViewPasses, mate % kTeamSize)).openness >= 1; }
  float SquaredFromTheirGoal(uint32_t mate) { return Ask<float>(pes_fn_140587E70, analysis_, int(t_.he->forward), mate); }
  bool HasAnOpponentNear(uint32_t mate, float metres) {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const Near& nearest = At<Near>(analysis_ + kAnalysisNearestOpponent + mate * kEachMan + (other < 2 ? other * kEachSide : 0));
    return IsPlayer(nearest.player) && metres * metres > nearest.squared_distance;
  }
  float SquaredFromTheBallInASixthOfASecond(uint32_t) { return SquaredFromTheBall(kPlaceAtTheBall, Ask<uint32_t>(pes_fn_141E532E0) / 6); }
  float SquaredFromTheBallIn(uint32_t, float seconds) {
    constexpr float kRound = 0.5f;
    return SquaredFromTheBall(kPlace, uint32_t(int64_t(Ask<float>(pes_fn_141E532D0) * seconds + kRound)));
  }
  void NoteTheBest(float distance) { Hold(6, distance); }

  void PlayTo(uint32_t mate) {
    mate_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), mate);
    mate_info_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), mate);
    answer_.act = kPass, answer_.receiver = int32_t(mate);
  }
  bool IsRunningForward(uint32_t, float degrees) {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h, as PES has it (2.5f / 3.6f is one step off)
    const float runs = Ask<float>(pes_fn_140458740, mate_motion_, kSlowest_mPerS / Ask<float>(pes_fn_141E532D0));
    return !(degrees < std::abs(Ask<float>(pes_fn_14043A0A0, At<float>(team_ + kTeamHeading), runs)));
  }
  // Already on his way: 0x140A58320 answers neither 0 nor 2, and it answers 4 or he is fast (OPEN what it answers).
  bool IsOnHisWay(uint32_t, float kmh) {
    const int kind = Ask<int>(pes_fn_140A58320, mate_info_);
    const float speed = Ask<float>(pes_fn_140477130, mate_motion_);
    Hold(6, kmh);
    if ((uint32_t(kind) & 0xFFFFFFFD) == 0) return false;
    return kind == 4 || speed > kmh;
  }
  bool IsTheWayAheadOfHimEmpty(uint32_t mate, const Numbers& n) {
    Vec3& from = At<Vec3>(entry_ - kFrom);
    from = At<Vec3>(mate_motion_ + kMotionPosition);
    At<float>(entry_ - kBearing) = pes::Wrapped(Ask<float>(pes_fn_140439F90, analysis_, int(t_.he->forward), mate));
    Do(pes_fn_140A8F7C0, entry_ - kFrom, entry_ - kBearing, n.ahead_m);
    const uint64_t found = entry_ - kFound;
    Do(pes_fn_1421085B0, found + 4);
    At<uint32_t>(found) = 0xFF;
    Do(pes_fn_141587AA0, found + 4);
    At<float>(entry_ - kLaneBearing) = At<float>(entry_ - kBearing);
    At<Vec3>(entry_ - kPlace) = from;
    const uint32_t ticks = Ask<uint32_t>(pes_fn_141E532E0) >> 2;
    Do(pes_fn_14063D2F0, found, t_.teams, me_, side_, entry_ - kPlace, entry_ - kLaneBearing, n.lane_length_m, n.lane_angle_deg, n.lane_width_m,
       0, ticks, 0, uint32_t(0xFFFFFFFF));
    return Ask<uint32_t>(pes_fn_1421B7D40, found + 4) == 0;
  }
  bool CanBeAOneTwo(uint32_t mate) { return Ask<bool>(pes_fn_142128C10, t_at_) && Ask<bool>(pes_fn_142124950, t_at_, mate); }
  void AsAOneTwo() { answer_.one_two = 1; }
  void IntoSpace() { answer_.how = kIntoSpace; }
  void ToHisFeet() { answer_.how = kToFeet; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  void Hold(int which, float value) { s_.xmm[which][0] = std::bit_cast<uint32_t>(value), s_.xmm[which][1] = 0; }
  // How far the mate looked at will be from the ball, PES keeping each of its two places where it does.
  float SquaredFromTheBall(uint64_t place, uint32_t ticks) {
    PlaceIn(entry_ - place, mate_motion_, ticks);
    return Ask<float>(pes_fn_140A8F890, AddressOf(t_.senses->ball), entry_ - place);
  }
  void PlaceIn(uint64_t at, uint64_t motion, uint32_t ticks) {
    const Vec3 &now = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    const float t = float(ticks);
    At<Vec3>(at) = {t * v.x + now.x, t * v.y + now.y, t * v.z + now.z};
  }

  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_, entry_;
  const uint32_t me_, side_;
  const uint64_t analysis_, clip_, team_;
  uint64_t registers_[6][2];
  uint64_t list_ = 0, mate_motion_ = 0, mate_info_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfAVolley(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  {
    Volley he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8], entry);
    ThinkOfAHighBallFirstTime(he);
  }
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142129BE0, ThinkOfAVolley, {s.gpr[RDX], sizeof(Answer)})
