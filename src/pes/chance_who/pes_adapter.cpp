// Who may make a chance run (0x140606CD0): the fourth function of the chance run, asked by the run choice before anything else. For every man of the
// side, one test after another; the first that lets him through, or bars him, settles it. See README.md.
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../pes_names.hpp"
#include "../pes_replace.hpp"
#include "../role.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                              \
  X(140CA1A50) X(1405938A0) X(1405969B0) X(140A48A30) X(140A489D0) X(140A3AF90) X(141B59E20) X(140A57800) X(140A3E190) X(140A48A10) X(140A62180)      \
  X(140A627E0) X(140A4F230) X(1405AAF00) X(141E5D4C0) X(1405C0F00) X(140A40000) X(1405A7FE0) X(1405A7BE0) X(14060A750) X(140593430) X(140608570)      \
  X(1406087A0) X(140609350) X(140608AC0) X(1405A5B20) X(1405A0D20) X(140A714E0) X(140A4C6E0) X(140A64030) X(140A50250) X(14060A100) X(1405A9950)      \
  X(140439EF0) X(14043A020) X(140A4E720) X(140A4C720) X(1405A8290) X(1405A5400) X(140A4C9A0) X(1404C8E60) X(1406046B0) X(140609B40) X(140609E60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Role;
using pes::defence::kCenteringGet;
using pes::defence::kMoveOnPass;
using pes::runs::kFirstWideKind;
using pes::runs::kSecondWideKind;
using pes::runs::Context;
using pes::runs::kTeamStates;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

// The run's object: who was noted for which kind of run; each note but the mask's own is one man.
constexpr uint64_t kStartedFrame = 0x29C, kSetOff = 0x2A0, kByTheFirstSearch = 0x2A4, kByTheSecond = 0x2A8, kStarter = 0x2B8, kWideKinds = 0x2BC,
                   kNotes = 0x29C, kNotesEnd = 0x2C8;
constexpr uint32_t kNobody = 0xFF;
// The team.
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamHasTheBall = 0x255, kTeamUnknownA508 = 0xA508, kTeamEverybodyBack = 0xB8A3,
                   kTeamMayRun = 0xB8B8, kTeamHeldBack = 0xC128, kTeamPositions = 0x4C00, kTeamRecords = 0x28C, kTeamRecordBytes = 0x40;
constexpr uint32_t kRecordSetOff = 2;  // OPEN: the word of a man's run record that says he has set off
// The match, its analysis and what else is looked at.
constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMainMatch = 0x270, kMainPitch = 0x2AA8, kMainBall = 0x40, kAnalysisOfMatchAi = 0x18,
                   kEventsOfMatchAi = 0xE0, kEventType = 0x00, kEventRestart = 0x1C, kAnalysisLines = 0x40, kAnalysisLineBytes = 0x14,
                   kAnalysisCount60 = 0x60, kAnalysisCount68 = 0x68 /* a number a side; OPEN what they count */, kAnalysisNearest = 0x22E4C, kAnalysisManBytes = 0xC8, kAnalysisSideBytes = 0x58,
                   kAnalysisBall = 0x2482C, kRanksOfMen = 0xB2, kBodyPlace = 0x55C, kBodyFacing = 0x554, kPitchRunsStop = 0x20,
                   kRecordPassing = 0x24, kRecordSkills = 0x48, kRegistryRuns = 0xC3, kRunsMargin = 0x74;
constexpr int kInPlay = 1;
constexpr int kRunSwitch = 0x17;                   // handed to 0x140CA1A50, which answers yes to anything in the finished game
constexpr uint32_t kWeightedPass = 13;                        // a skill, by its bit: it adds to the passer's number
constexpr int kHolePlayer = 9, kDefensiveFullBack = 17;       // playing styles, by their bit (docs/re/pes-re-playing-styles.md)

// How far ahead of the ball a man may be and still be picked, metres along the pitch.
constexpr float kReachTactic_m = 15.0f, kReachNoTactic_m = 21.0f;       // by the team's tactic 1
constexpr float kBesideNear_m = 12.0f, kBesideFar_m = 30.0f;            // across from the ball: the whole bonus of five up to the first,
constexpr float kBesideFall = -18.0f, kBesideBonus_m = 5.0f;            // none from the second
constexpr float kNeeded_m = 24.0f, kCertain_m = 26.0f, kLeast_m = 22.0f, kSpecial_m = 35.0f, kMost_m = 37.0f, kNoLimit_m = 1000.0f;
// The passer's number: nothing up to the first, everything from the second.
constexpr float kPassingFrom = 75.0f, kPassingFull = 95.0f, kPassingSpan = 20.0f, kPassingBonus_m = 18.0f;
constexpr uint8_t kSkillAdds = 10;
constexpr float kFarAcross_m = 42.0f;               // farther from the ball across the pitch, nobody runs
constexpr float kBallMovedSquared = 16.0f;          // after a restart of one kind
constexpr float kBehindMargin_m = -5.0f;
constexpr float kFacingHim_deg = 45.0f, kWayLength_m = 80.0f, kWayWidth_m = 30.0f, kNearSquared = 400.0f;
constexpr float kLineLag_m = -15.0f;
constexpr float kShadow = -2.4f, kFarSquared = 576.0f, kCrowdedSquared = 225.0f, kLooseSquared = 49.0f;

// A ramp: 0 up to `from`, 1 from `full`, straight between.
inline float Ramp(float value, float from, float full, float span) { return value <= from ? 0.0f : value >= full ? 1.0f : (value - from) / span; }

class Mask {
 public:
  Mask(PesState& s, uint64_t run, const Context& c, uint64_t team) : s_(s), run_(run), c_(c), team_(team) {}

  uint32_t Men() {
    if (!Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch)) return 0;
    if (!At<uint8_t>(c_.team + kTeamHasTheBall) || At<int32_t>(Match() + kMatchPlay) != kInPlay) ForgetWhoSetOff();
    for (uint64_t note = kByTheFirstSearch; note < kNotesEnd; note += 4) Note(note) = kNobody;  // noted anew each time
    if (At<int32_t>(c_.team + kTeamUnknownA508) == 0) return 0;
    const bool may_run = Call<bool>(s_, pes_fn_1405938A0, c_.match_ai, c_.side, 0x7E);
    if (!At<uint8_t>(c_.team + kTeamHasTheBall)) return 0;
    passer_ = Call<uint32_t>(s_, pes_fn_1405969B0, c_.match_ai, c_.side);
    if (passer_ >= kPlayers) return 0;
    if (At<uint32_t>(run_ + kSetOff) < kPlayers) KeepTheOneWhoSetOff();
    Survey();
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if ((uint32_t(player) > 21 || !At<uint8_t>(Match() + kMatchOnPitch + player)) ) continue;
      if (Weigh(man, player, may_run)) marked_ |= 1u << man;
    }
    return marked_;
  }

 private:
  uint64_t Match() const { return At<uint64_t>(Main() + kMainMatch); }
  uint64_t TeamOf() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint32_t& Note(uint64_t which) { return At<uint32_t>(run_ + which); }

  void ForgetWhoSetOff() {
    Note(kSetOff) = kNobody;
    Note(kStartedFrame) = 0;
  }

  // A man of the side on a chance run whose record says he has set off is remembered; else the one remembered is forgotten unless the passer.
  void KeepTheOneWhoSetOff() {
    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + man);
      if ((uint32_t(player) > 21 || !At<uint8_t>(Match() + kMatchOnPitch + player))) continue;
      if (At<int32_t>(TeamOf() + kTeamStates + 4 * man) != kChance) continue;
      if (At<uint32_t>(TeamOf() + kTeamRecords + kTeamRecordBytes * man) != kRecordSetOff) continue;
      Note(kSetOff) = player;
      Note(kStartedFrame) = At<uint32_t>(Match() + kMatchFrame);
      return;
    }
    Note(kSetOff) = passer_ == Note(kSetOff) ? passer_ : kNobody;
  }

  // What is looked up once for all the men.
  void Survey() {
    analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    side_object_ = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0);
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    facing_ = At<float>(Body(passer_) + kBodyFacing);
    const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
    count68_ = At<int32_t>(analysis_ + kAnalysisCount68 + 4 * int64_t(c_.side));
    their_line_ = At<float>(analysis_ + kAnalysisLines + kAnalysisLineBytes * other);
    count60_ = At<int32_t>(analysis_ + kAnalysisCount60 + 4 * int64_t(c_.side));
    ball_ = analysis_ + kAnalysisBall;
    const uint64_t ball_now = Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    heading_ = At<float>(c_.team + kTeamHeading);

    passing_bonus_ = 0.0f;
    if (Call<int>(s_, pes_fn_140A62180, c_.match_ai, c_.side, 1) == 0 && Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0) < kPlayers) {
      const auto record = [&] {
        const uint64_t object = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
        return Call<uint64_t>(s_, pes_fn_141B59E20, Call<uint64_t>(s_, pes_fn_140A3AF90, object, passer_));
      };
      uint8_t passing = At<uint8_t>(record() + kRecordPassing);
      if (At<uint32_t>(record() + kRecordSkills) >> kWeightedPass & 1) passing += kSkillAdds;
      passing_bonus_ = Ramp(float(passing), kPassingFrom, kPassingFull, kPassingSpan) * kPassingBonus_m;
    }

    uint8_t level = 0;
    uint32_t unused = 0;
    Call(s_, pes_fn_140A4F230, c_.match_ai, AddressOf(level), AddressOf(unused));
    level_ = level;
    special_ = Call<bool>(s_, pes_fn_1405AAF00, c_.match_ai, c_.side);
    const float x = At<float>(ball_now) - At<float>(ball_), z = At<float>(ball_now + 8) - At<float>(ball_ + 8);
    after_restart_ = At<int32_t>(event + kEventType) == 3 && At<int32_t>(event + kEventRestart) == 5 && z * z + x * x > kBallMovedSquared;
  }

  float Across(const Vec3& he) const { return std::fabs(he.z - At<float>(ball_ + 8)); }

  // May this man make one?
  bool Weigh(int man, uint32_t player, bool may_run) {
    const uint64_t vision = Call<uint64_t>(s_, pes_fn_141E5D4C0, c_.registry, kRegistryRuns);
    const float margin = At<float>(vision + kRunsMargin);
    Call<bool>(s_, pes_fn_1405C0F00, c_.match_ai, player, int(kChance));
    const uint32_t state = At<uint32_t>(c_.team + kTeamStates + 4 * man);

    // What he is doing has to give way to a chance run; an overlap does.
    if (!Call<bool>(s_, pes_fn_140A40000, state, int(kChance), player, team_) && state != kOverlap) return false;
    if (after_restart_ && state == kMoveOnPass) return false;
    if (Call<bool>(s_, pes_fn_1405A7FE0, c_.match_ai, player, 1) || Call<bool>(s_, pes_fn_1405A7BE0, c_.match_ai, player))
      if (state == kDiagonal || state == kCenteringGet || state == kOverlap) return false;

    // Searches that take a man whatever follows.
    if (Call<bool>(s_, pes_fn_14060A750, AddressOf(c_), player)) return true;
    if (!Call<bool>(s_, pes_fn_140593430, c_.match_ai, c_.team, player, int(kChance))) return false;
    if (Call<bool>(s_, pes_fn_140608570, c_.match_ai, player)) return Note(kByTheFirstSearch) = player, true;
    if (Call<bool>(s_, pes_fn_1406087A0, c_.match_ai, player)) return Note(kByTheSecond) = player, true;
    if (Note(kSetOff) >= kPlayers && Note(kWideKinds) >= kPlayers && Note(kWideKinds + 4) >= kPlayers && Note(kWideKinds + 8) >= kPlayers &&
        Call<bool>(s_, pes_fn_140609350, c_.match_ai, player))
      return Note(kStarter) = player, true;
    if (Note(kStarter) >= kPlayers) {
      uint8_t kind = 0;
      if (Call<bool>(s_, pes_fn_140608AC0, c_.match_ai, player, AddressOf(kind))) {
        Note(kWideKinds + 4 * (kind == kFirstWideKind ? 0 : kind == kSecondWideKind ? 1 : 2)) = player;
        return true;
      }
    }
    if (state == kOverlap) return false;

    // The ordinary way in.
    if (!(At<int32_t>(c_.team + kTeamMayRun) >> man & 1)) return false;
    if (At<uint16_t>(c_.team + kTeamHeldBack) >> man & 1) return false;
    const Vec3& he = At<Vec3>(Body(player) + kBodyPlace);
    if (float(int8_t(forward_)) * he.x > At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchRunsStop)) return false;
    if (!may_run) return false;
    const bool certain = Call<bool>(s_, pes_fn_1405A5B20, c_.match_ai, player);
    const bool alone = Call<bool>(s_, pes_fn_1405A0D20, c_.match_ai, player);
    const uint8_t rank = At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A714E0, analysis_, forward_) + player + kRanksOfMen);
    if (rank >= 2 && count68_ != 0 && count60_ > 1 && !alone && !Call<bool>(s_, pes_fn_140A4C6E0, ball_, AddressOf(he), forward_, kBehindMargin_m))
      return false;

    const Role role = At<Role>(c_.team + kTeamPositions + 4 * man);
    if (At<uint8_t>(c_.team + kTeamEverybodyBack) && role <= Role::kCentralMidfielder) return false;
    const bool full_back_who_goes = role == Role::kFullBack && !Call<bool>(s_, pes_fn_140A64030, player, kDefensiveFullBack, side_object_, c_.team);
    const bool forward_man = level_ <= 3 && (role >= Role::kCentralMidfielder || full_back_who_goes);
    if (!forward_man && !WithinReach(player, he, certain)) return false;

    if (Across(he) > kFarAcross_m) return false;
    if (!forward_man && rank > 1 && !alone &&
        !Call<bool>(s_, pes_fn_140A64030, player, kHolePlayer, side_object_, c_.team) && !OnTheWay(player, he, role, alone, margin))
      return false;
    return IsOpen(player, he);
  }

  // Not too far ahead of the ball.
  bool WithinReach(uint32_t player, const Vec3& he, bool certain) {
    const float across = Across(he);
    const float near = across <= kBesideNear_m ? 1.0f : across >= kBesideFar_m ? 0.0f : (across - kBesideFar_m) / kBesideFall;
    const float base = Call<int>(s_, pes_fn_140A62180, c_.match_ai, c_.side, 1) == 0 ? kReachNoTactic_m : kReachTactic_m;
    float reach = base + near * kBesideBonus_m;
    if (Call<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 2) > 0) reach = std::max(reach, kNeeded_m);
    if (certain) reach = kCertain_m;
    reach += passing_bonus_;
    if (Call<bool>(s_, pes_fn_14060A100, AddressOf(c_), player)) reach = std::clamp(reach, kLeast_m, kNoLimit_m);
    float cap = std::min(reach, kMost_m);
    if (special_) cap = std::max(cap, kSpecial_m);
    if (Call<bool>(s_, pes_fn_1405A9950, c_.match_ai, passer_)) cap = std::clamp(cap, kNeeded_m, kNoLimit_m);
    cap += passing_bonus_;
    return !(std::fabs(he.x - At<float>(ball_)) > cap);
  }

  // A man behind the others gets through only if the way to him is open.
  bool OnTheWay(uint32_t player, const Vec3& he, Role role, bool alone, float margin) {
    const float bearing = Call<float>(s_, pes_fn_140439EF0, ball_, AddressOf(he));
    const float x = At<float>(ball_) - he.x, z = At<float>(ball_ + 8) - he.z;
    if (role >= Role::kCentralMidfielder && Call<float>(s_, pes_fn_14043A020, bearing, AddressOf(facing_)) <= kFacingHim_deg &&
        !Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, player, heading_, kWayLength_m, kWayWidth_m, alone, 1, 0.0f) && z * z + x * x >= kNearSquared)
      return true;
    const float lag = special_ && (role >= Role::kCentralMidfielder || role == Role::kFullBack) ? -kLineLag_m : 0.0f;
    return Call<bool>(s_, pes_fn_140A4C720, their_line_, he.x, forward_, -margin - lag);
  }

  // The last look: nothing bars him.
  bool IsOpen(uint32_t player, const Vec3& he) {
    if (Call<bool>(s_, pes_fn_1405A8290, c_.match_ai, player, 0)) return false;
    if (Call<bool>(s_, pes_fn_1405A5400, c_.match_ai, player) && Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, kShadow)) {
      const float x = At<float>(ball_) - he.x, z = At<float>(ball_ + 8) - he.z;
      if (z * z + x * x > kFarSquared) {
        const int other = uint32_t(c_.side) <= 1 ? c_.side == 0 : 0;
        const uint64_t nearest = analysis_ + int64_t(int32_t(player)) * int64_t(kAnalysisManBytes) + kAnalysisNearest + kAnalysisSideBytes * other;
        if (At<uint32_t>(nearest) >= kPlayers) return false;
        if (At<float>(nearest + 4) > kCrowdedSquared) return false;
      }
    }
    if (Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0) >= kPlayers &&
        Call<float>(s_, pes_fn_1404C8E60, At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi), passer_) > kLooseSquared &&
        Call<bool>(s_, pes_fn_140A4C720, At<float>(ball_), he.x, forward_, -kLineLag_m))
      return false;
    if (!Call<bool>(s_, pes_fn_1406046B0, AddressOf(c_), player)) return false;
    if (Call<bool>(s_, pes_fn_140609B40, AddressOf(c_), player)) return false;
    return !Call<bool>(s_, pes_fn_140609E60, AddressOf(c_), player);
  }

  PesState& s_;
  const uint64_t run_;
  const Context& c_;
  const uint64_t team_;
  uint32_t marked_ = 0, passer_ = 0;
  uint64_t analysis_ = 0, side_object_ = 0, ball_ = 0;
  uint8_t forward_ = 0, level_ = 0;
  bool special_ = false, after_restart_ = false;
  int32_t count60_ = 0, count68_ = 0;
  float facing_ = 0, their_line_ = 0, heading_ = 0, passing_bonus_ = 0;
};

// (the run, what the manager handed out, the team) -> a bit a man
void ChanceMask(PesState& s) { s.gpr[RAX] = Mask(s, s.gpr[RCX], At<Context>(s.gpr[RDX]), s.gpr[R8]).Men(); }

}  // namespace

PES_REPLACE_ANSWERS(140606CD0, ChanceMask, 4, {s.gpr[RCX] + kNotes, kNotesEnd - kNotes})
