// The man who kicks as PES's memory has him (its match::AnimePlayer) from the start of his swing to the touch of the ball: what the adapters of the kick_* modules share.
// Lengths in metres, angles in degrees (bearings 0 to 360), PES's velocities in metres a step.
#pragma once
#include <cstddef>
#include <cstdint>

#include "ball_flight/pes_memory.hpp"
#include "dice.hpp"
#include "pes_call.hpp"
#include "pes_math.hpp"

void pes_fn_140A48910(PesState& s);  // (match, player) -> his PlayerInfo
void pes_fn_140A489F0(PesState& s);  // (match, player) -> his record, with his abilities
void pes_fn_1406E6660(PesState& s);  // (kicker, ability) -> its points
void pes_fn_1406EAD40(PesState& s);  // (kicker, skill) -> he has it

namespace pes::kick {

using ball_flight::Vec3;

inline constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainField = 0x2AA8;
inline constexpr uint64_t kTeamsAnalysis = 0x18;
inline constexpr uint64_t kFieldHalfGoal = 0x08, kFieldGoalHeight = 0x0C, kFieldBoxLine = 0x18;  // the penalty area's line, from the middle of the pitch

// What the ball is hit with. The names are those of PES's own clips.
enum class Part : int8_t {
  kHead = 0,
  kDivingHead = 1,
  kInfront = 2,          // between instep and inside
  kInside = 3,
  kInstep = 4,
  kOverhead = 5,         // overhead kicks, and the blind blasts of a man at full stretch
  kHighVolley = 6,       // the instep at the height of his hips and above
  kFalling = 7,          // sliding or falling
  kHeel = 8,             // and the sole
  kOutside = 9,
  kToe = 10,
  kRabona = 11,
  kInfrontOrInside = 12, // as the ball's height asks
  kBrokenOff = 13,
};
inline bool IsHeader(Part part) { return part == Part::kHead || part == Part::kDivingHead; }

enum class Swing : int8_t { kShort = 0, kMiddle = 1, kLong = 2, kHeader = 3, kBrokenOff = 4 };

// One of PES's 150 ways to kick, 0x14344E380.
struct Technique {
  int32_t kind;
  int32_t speed_row;  // of the speeds it allows (kick_speed)
  int32_t unknown_08;
  Part part;
  Swing swing;
  uint8_t unknown_0E[2];
};
static_assert(sizeof(Technique) == 0x10 && offsetof(Technique, part) == 0x0C && offsetof(Technique, swing) == 0x0D);

// The kinds that are asked for by number.
enum Kind : int {
  kNoKind = -1,
  kLongInfront = 28,
  kLongInside = 39,
  kMiddleInside = 42,
  kLongInstep = 65,
  kKinds = 150,
};
inline const Technique& TechniqueOf(int kind) {
  constexpr uint64_t kTable = 0x14344E380;
  return At<const Technique>(kTable + sizeof(Technique) * (kind >= 1 && kind <= kKinds ? kind : kMiddleInside));
}
inline bool IsCurveKind(int kind) { return kind >= 100 && kind <= 104; }
inline bool IsStretchedKind(int kind) { return (kind >= 10 && kind <= 13) || (kind >= 121 && kind <= 134); }  // 0x140724590: he only just gets there
inline bool IsBackwardKind(int kind) { return (kind >= 14 && kind <= 16) || (kind >= 135 && kind <= 142); }    // 0x140726610: of a ball behind him
inline bool IsJostledKick(int kind) { return kind == 55 || kind == 63; }                                         // clips named "jostle": with a man on him
inline bool IsScoop(int kind) { return kind == 38 || kind == 106 || kind == 107; }                                 // chips off the ground
inline bool IsLateKick(int kind) {  // 0x1407240F0: clips named "late", he strikes the ball when it is already beside him
  for (const int late : {29, 30, 35, 37, 40, 41, 54, 62, 71, 138, 140, 143, 146})
    if (kind == late) return true;
  return false;
}
inline bool IsVeryLateKick(int kind) { return kind == 5 || kind == 6 || kind == 9 || kind == 72; }  // 0x1407241A0: more of them
inline bool IsTurningHeader(int kind) {  // 0x140726660: headers whose clips PES names "_r"; INF: he turns to them
  return (kind >= 7 && kind <= 9) || kind == 12 || kind == 13 || kind == 24 || kind == 27;
}
inline bool IsSidewaysKind(int kind) {                                                                         // 0x140726640: of a ball beside him
  return kind == 17 || kind == 19 || kind == 20 || kind == 26 || (kind >= 143 && kind <= 147);
}

// Where the ball goes, seen from where he faces, in steps of 22.5 degrees; the signs are those of a kick with the right foot.
enum class Direction : int8_t {
  kBehindMinus = 0,
  kMinus135 = 2,
  kMinus90 = 4,
  kMinus45 = 6,
  kMinus22 = 7,
  kAhead = 9,
  kPlus45 = 11,
  kPlus90 = 13,
  kPlus135 = 15,
  kBehindPlus = 17,
};

// What his body does (PES's motion actions), of those a kick is played in.
enum class Action : int8_t { kLoftedPass = 8, kGroundPass = 9, kShot = 10, kShortCorner = 51, kGoalKick = 63, kPuntKick = 65 };
inline bool IsOpenPlayKick(Action action) { return action >= Action::kLoftedPass && action <= Action::kShot; }  // 0x140A6E340

// How the ball is to be played (docs/re/pes-re-kick-kinds.md, 2); INF, but for 9 to 12.
enum class Style : uint8_t {
  kNone = 0,
  kGroundPass = 1,
  kGroundPass2 = 2,
  kThroughPass = 3,
  kThroughPass2 = 4,
  kLoftedPass = 5,
  kHighPass = 6,
  kLowPass = 7,
  kClearance = 8,
  kShot = 9,
  kControlledShot = 10,
  kChipShot = 11,
  kKnuckleShot = 12,
  kShot13 = 13,
  kShot14 = 14,
  kStaggers = 15,       // INF: he was knocked off his balance while he kicked
};

enum class Ability : int { kFinishing = 0x1A, kLowPass = 0x1B, kLoftedPass = 0x1C, kHeading = 0x1D, kWeakFootUse = 0x26, kPhysicalContact = 0x28, kKickingPower = 0x2A, kStrongFoot = 0x34 };
inline constexpr int kRightFooted = 0;  // of kStrongFoot

enum class Skill : int {
  kHeading = 6,
  kLongRangeCurler = 7,
  kKnuckleShot = 8,
  kAcrobaticFinishing = 9,
  kHeelTrick = 10,
  kFirstTimeShot = 11,
  kOneTouchPass = 12,
  kPinpointCrossing = 14,
  kAcrobaticClear = 24,
  kChipShotControl = 31,
  kLongRangeShooting = 39,
  kThroughPassing = 40,
};

inline constexpr int8_t kOrderedCross = 0x13;  // INF, of Kicker::order

// Which kick he has chosen.
struct Choice {
  int kind;
  int height_band;  // where he meets the ball: 0 on the ground, 9 above his head
  Direction direction;
  int on_the_run;   // 1: faster than 12 km/h when he chose (0x140837FC0)
};

struct Kicker {
  uint8_t unknown_0000[0x08];
  Vec3 position, position_before;       // now and a step ago
  float facing;
  uint8_t unknown_0024[0xAC9 - 0x24];
  Action action;                        // Action; PES asks for this and the next four by the virtual functions at 0x1425E3508
  uint8_t unknown_0ACA[0xAE0 - 0xACA];
  uint16_t clip;                        // of PES's 4,389, by its name in the table at 0x14351E590
  uint8_t unknown_0AE2[2];
  uint16_t action_frames;               // INF: how long his action has lasted
  uint8_t unknown_0AE6[0xB04 - 0xAE6];
  uint8_t unknown_0B04;                 // INF: steps of his action
  uint8_t unknown_0B05[0xB1C - 0xB05];
  float speed;                          // km/h, now
  uint8_t unknown_0B20[0xBE4 - 0xB20];
  float wanted_bearing;                 // where the ball is to go, as last asked for
  uint8_t unknown_0BE8[0x2458 - 0xBE8];
  int8_t number, order;                 // the order: INF
  uint8_t unknown_245A[2];
  Style style;
  Style style_before;
  uint8_t unknown_245E[2];
  uint32_t flags;                       // kLate, kHammered
  uint8_t unknown_2464[0x2472 - 0x2464];
  bool with_left;                       // the clips are made for the right foot; this one is mirrored
  uint8_t unknown_2473[0x247C - 0x2473];
  float facing_at_clip;                 // when this clip began,
  Vec3 velocity_at_clip;                //   and how he moved then
  uint8_t unknown_248C[0x2752 - 0x248C];
  int16_t kind;                         // of kick; kNoKind at a set piece
  int8_t height_band;                   // these four: Choice
  Direction direction;
  int8_t on_the_run;
  uint8_t unknown_2757[0x275C - 0x2757];
  float facing_before_turn;             // a clip that turns him: where he faced before,
  float turned_share;                   //   and how much of the turn is behind him
  float facing_at_start;                // where he faced when he began to swing
  float swinging_s;                     // since then
  uint8_t unknown_276C[0x2816 - 0x276C];
  uint8_t frames_since_jostle;          // INF: up to 255
  uint8_t unknown_2817[0x281C - 0x2817];
  float sprint;                         // 0 to 100: percent of a second he has been at 20 km/h or more (0x1406F6790)
  uint8_t unknown_2820[0x2BC8 - 0x2820];
  float aimed_bearing;                  // of the stick
  uint8_t unknown_2BCC[4];
  float gauge;                          // 0 to 1
  uint8_t unknown_2BD4[0x2BF4 - 0x2BD4];
  Vec3 target;                          // where the ball is to go
  uint8_t unknown_2C00[0x2D14 - 0x2C00];
  uint8_t orders;                       // kManual, kAimed
  uint8_t unknown_2D15[0x32D0 - 0x2D15];
  Dice dice;
  uint8_t unknown_32E4[0x3AC0 - 0x32E4];
  uint64_t teams;                       // PES's view of the match for both teams; its +0x18 is the analysis
};
static_assert(offsetof(Kicker, action_frames) == 0xAE4 && offsetof(Kicker, speed) == 0xB1C && offsetof(Kicker, sprint) == 0x281C);
static_assert(offsetof(Kicker, aimed_bearing) == 0x2BC8 && offsetof(Kicker, orders) == 0x2D14);
static_assert(offsetof(Kicker, teams) == 0x3AC0 && offsetof(Kicker, unknown_0B04) == 0xB04);
static_assert(offsetof(Kicker, facing) == 0x20 && offsetof(Kicker, wanted_bearing) == 0xBE4 && offsetof(Kicker, flags) == 0x2460);
static_assert(offsetof(Kicker, facing_at_clip) == 0x247C && offsetof(Kicker, height_band) == 0x2754 && offsetof(Kicker, facing_before_turn) == 0x275C);
static_assert(offsetof(Kicker, frames_since_jostle) == 0x2816 && offsetof(Kicker, gauge) == 0x2BD0 && offsetof(Kicker, dice) == 0x32D0);
static_assert(offsetof(Kicker, action) == 0xAC9 && offsetof(Kicker, clip) == 0xAE0 && offsetof(Kicker, number) == 0x2458 && offsetof(Kicker, style) == 0x245C);
static_assert(offsetof(Kicker, with_left) == 0x2472 && offsetof(Kicker, kind) == 0x2752);
static_assert(offsetof(Kicker, facing_at_start) == 0x2764 && offsetof(Kicker, target) == 0x2BF4);
inline bool Swings(const Kicker& kicker) { return kicker.facing_at_start < kFullTurn; }  // PES sets it to 720 when he does not
inline constexpr uint8_t kManual = 1u << 0;   // INF: the user gives the direction himself, without help
inline constexpr uint8_t kAimed = 1u << 5;    // INF: the user aims the shot at a place in the goal
inline constexpr uint32_t kLate = 1u << 29;  // INF: like the kinds that are struck late
inline constexpr uint32_t kHammered = 1u << 21;  // kick_speed: he met a coming ball so well that he may hit it harder than the kick allows

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
// Of any player, by his number.
inline int PointsOf(PesState& s, uint32_t player, Ability ability) {
  constexpr uint64_t kAbilities = 0x70;
  return At<uint8_t>(Call<uint64_t>(s, pes_fn_140A489F0, Main(), player) + kAbilities + int(ability));
}
inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;
inline bool IsPlayer(uint32_t number) { return number < kPlayers; }
inline int SideOf(int player) { return player >= kTeamSize && player < kPlayers; }

// What everybody may know of a player.
struct PlayerInfo {
  uint8_t unknown_00;
  int8_t action;
  uint8_t unknown_02[6];
  uint32_t flags;
  uint8_t unknown_0C[0x2C - 0x0C];
  uint8_t unknown_2C;
  uint8_t unknown_2D[0x3C - 0x2D];
  uint8_t unknown_3C;
};
static_assert(offsetof(PlayerInfo, flags) == 0x08 && offsetof(PlayerInfo, unknown_2C) == 0x2C && offsetof(PlayerInfo, unknown_3C) == 0x3C);
inline const PlayerInfo& InfoOf(PesState& s, uint32_t player) { return At<const PlayerInfo>(Call<uint64_t>(s, pes_fn_140A48910, Main(), player)); }

// One man's list of the others, both sides nearest first; in the analysis of the match at kNearLists.
struct NearTo {
  struct Man {
    uint32_t player;
    float squared_distance;
  } others[2][kTeamSize];
  uint8_t unknown_B0[2];
  uint8_t place[kPlayers];

  float DistanceOf(uint32_t player) const { return std::sqrt(others[SideOf(int(player))][place[player]].squared_distance); }
};
static_assert(sizeof(NearTo) == 0xC8 && offsetof(NearTo, place) == 0xB2);
inline constexpr uint64_t kNearLists = 0x22E4C, kBearingLists = 0x23F7C;  // the second: float[22] a man, degrees, not yet wrapped

// The kicker and PES's questions of him.
class KickerView {
 public:
  KickerView(PesState& s, uint64_t at) : s_(s), at_(at) {}

  const Kicker& Memory() const { return At<const Kicker>(at_); }
  Dice& HisDice() const { return At<Kicker>(at_).dice; }
  const Kicker* operator->() const { return &Memory(); }
  uint64_t Address() const { return at_; }

  int Points(Ability ability) const { return Call<int32_t>(s_, pes_fn_1406E6660, at_, int(ability)); }
  bool Has(Skill skill) const { return Call<bool>(s_, pes_fn_1406EAD40, at_, int(skill)); }

  // A number from 22 on (signed) takes man 0's lists, as PES.
  const NearTo& Near() const { return At<const NearTo>(Analysis() + kNearLists + (Memory().number < kPlayers ? sizeof(NearTo) * Memory().number : 0)); }
  float BearingTo(uint32_t player) const {
    return At<const float[kPlayers]>(Analysis() + kBearingLists + (Memory().number < kPlayers ? sizeof(float[kPlayers]) * Memory().number : 0))[player];
  }

  bool IsWithWeakFoot() const {
    const bool is_right_footed = Points(Ability::kStrongFoot) == kRightFooted;
    return is_right_footed == (*this)->with_left;
  }

  // Set pieces have no choice of their own: PES takes the one most like them.
  Choice Chosen() const {
    const Kicker& he = Memory();
    if (he.kind != kNoKind) return {he.kind, he.height_band, he.direction, he.on_the_run};
    Choice choice = {.kind = kLongInside, .height_band = 0, .direction = Direction::kPlus45, .on_the_run = 1};
    if (he.action == Action::kShortCorner) choice.kind = kMiddleInside;
    if (he.action == Action::kGoalKick) choice.kind = kLongInfront;
    if (he.action == Action::kPuntKick) choice.kind = kLongInstep, choice.height_band = 2;
    return choice;
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(Memory().teams + kTeamsAnalysis); }

  PesState& s_;
  uint64_t at_;
};

// The ball the match is played with, 0x1436F3DC8 -> +0x40; it begins with its track.
struct Ball {
  ball_flight::BallTrack track;
  uint8_t unknown_2798[0x290C - 0x2798];
  uint8_t unknown_290C[0x18];
  bool unknown_2924;
  uint8_t unknown_2925[0x2944 - 0x2925];
  float bearing;                        // of its course
  Vec3 velocity;                        // metres a second
};
static_assert(offsetof(Ball, unknown_2924) == 0x2924 && offsetof(Ball, bearing) == 0x2944 && offsetof(Ball, velocity) == 0x2948);

inline float StepsPerSecond() { return At<float>(0x14351AE54); }  // 54 in a match
inline float KmhOf(float metres_a_step) { return StepsPerSecond() * 60 * 60 / 1000 * metres_a_step; }
inline float StepOf(float kmh) { return kmh * 1000 / (StepsPerSecond() * 3600); }

// The ball's movement in metres a step, now (0) or in the step that ends so many steps from now.
inline float FlatLength(const Vec3& v) { return std::sqrt(v.z * v.z + v.x * v.x); }
inline Vec3 MovementOf(const Ball& ball, int step) {
  if (step == 0) return {ball.velocity.x / StepsPerSecond(), ball.velocity.y / StepsPerSecond(), ball.velocity.z / StepsPerSecond()};
  const Vec3 &from = ball.track.sample[step - 1].position, &to = ball.track.sample[step].position;
  return {to.x - from.x, to.y - from.y, to.z - from.z};
}

inline const Ball& TheBall() { return At<const Ball>(At<uint64_t>(Main() + kMainBall)); }
inline float FieldAt(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainField) + what); }

}  // namespace pes::kick
