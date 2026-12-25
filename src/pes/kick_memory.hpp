// The man who kicks as PES's memory has him (its match::AnimePlayer) from the start of his swing to the touch of the ball: what the adapters of the kick_* modules share.
// Lengths in metres, angles in degrees (bearings 0 to 360), PES's velocities in metres a step.
#pragma once
#include <cstddef>
#include <cstdint>

#include "ball_flight/pes_memory.hpp"
#include "dice.hpp"
#include "pes_call.hpp"
#include "pes_math.hpp"

void pes_fn_1406E6660(PesState& s);  // (kicker, ability) -> its points
void pes_fn_1406EAD40(PesState& s);  // (kicker, skill) -> he has it

namespace pes::kick {

using ball_flight::Vec3;

inline constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainField = 0x2AA8;
inline constexpr uint64_t kFieldBoxLine = 0x18;  // the penalty area's line, from the middle of the pitch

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
};

enum class Ability : int { kFinishing = 0x1A, kLowPass = 0x1B, kLoftedPass = 0x1C, kHeading = 0x1D, kWeakFootUse = 0x26, kPhysicalContact = 0x28, kKickingPower = 0x2A, kStrongFoot = 0x34 };
inline constexpr int kRightFooted = 0;  // of kStrongFoot

enum class Skill : int {
  kHeading = 6,
  kLongRangeCurler = 7,
  kKnuckleShot = 8,
  kHeelTrick = 10,
  kPinpointCrossing = 14,
  kChipShotControl = 31,
  kLongRangeShooting = 39,
  kThroughPassing = 40,
};

inline constexpr int8_t kOrderedCross = 0x13;  // INF, of Kicker::order

struct Kicker {
  uint8_t unknown_0000[0x08];
  Vec3 position;
  uint8_t unknown_0014[0x20 - 0x14];
  float facing;
  uint8_t unknown_0024[0xAC9 - 0x24];
  Action action;                        // Action; PES asks for this and the next four by the virtual functions at 0x1425E3508
  uint8_t unknown_0ACA[0xAE0 - 0xACA];
  uint16_t clip;                        // of PES's 4,389, by its name in the table at 0x14351E590
  uint8_t unknown_0AE2[0xBE4 - 0xAE2];
  float wanted_bearing;                 // where the ball is to go, as last asked for
  uint8_t unknown_0BE8[0x2458 - 0xBE8];
  int8_t number, order;                 // the order: INF
  uint8_t unknown_245A[2];
  Style style;
  uint8_t unknown_245D[3];
  uint32_t flags;                       // kLate, kHammered
  uint8_t unknown_2464[0x2472 - 0x2464];
  bool with_left;                       // the clips are made for the right foot; this one is mirrored
  uint8_t unknown_2473[0x247C - 0x2473];
  float facing_at_clip;                 // when this clip began,
  Vec3 velocity_at_clip;                //   and how he moved then
  uint8_t unknown_248C[0x2752 - 0x248C];
  int16_t kind;                         // of kick; kNoKind at a set piece
  int8_t height_band;                   // where he meets the ball: 0 on the ground, 9 above his head
  Direction direction;
  bool on_the_run;                      // faster than 12 km/h when he chose this kick (0x140837FC0)
  uint8_t unknown_2757[0x275C - 0x2757];
  float facing_before_turn;             // a clip that turns him: where he faced before,
  float turned_share;                   //   and how much of the turn is behind him
  float facing_at_start;                // where he faced when he began to swing
  float swinging_s;                     // since then
  uint8_t unknown_276C[0x2816 - 0x276C];
  uint8_t frames_since_jostle;          // INF: up to 255
  uint8_t unknown_2817[0x2BD0 - 0x2817];
  float gauge;                          // 0 to 1
  uint8_t unknown_2BD4[0x2BF4 - 0x2BD4];
  Vec3 target;                          // where the ball is to go
  uint8_t unknown_2C00[0x32D0 - 0x2C00];
  Dice dice;
};
static_assert(offsetof(Kicker, facing) == 0x20 && offsetof(Kicker, wanted_bearing) == 0xBE4 && offsetof(Kicker, flags) == 0x2460);
static_assert(offsetof(Kicker, facing_at_clip) == 0x247C && offsetof(Kicker, height_band) == 0x2754 && offsetof(Kicker, facing_before_turn) == 0x275C);
static_assert(offsetof(Kicker, frames_since_jostle) == 0x2816 && offsetof(Kicker, gauge) == 0x2BD0 && offsetof(Kicker, dice) == 0x32D0);
static_assert(offsetof(Kicker, action) == 0xAC9 && offsetof(Kicker, clip) == 0xAE0 && offsetof(Kicker, number) == 0x2458 && offsetof(Kicker, style) == 0x245C);
static_assert(offsetof(Kicker, with_left) == 0x2472 && offsetof(Kicker, kind) == 0x2752);
static_assert(offsetof(Kicker, facing_at_start) == 0x2764 && offsetof(Kicker, target) == 0x2BF4);
inline bool Swings(const Kicker& kicker) { return kicker.facing_at_start < kFullTurn; }  // PES sets it to 720 when he does not
inline constexpr uint32_t kLate = 1u << 29;  // INF: like the kinds that are struck late
inline constexpr uint32_t kHammered = 1u << 21;  // kick_speed: he met a coming ball so well that he may hit it harder than the kick allows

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

  // Set pieces have no kind of their own: PES takes the one most like them.
  int Kind() const {
    if ((*this)->kind != kNoKind) return (*this)->kind;
    switch ((*this)->action) {
      case Action::kShortCorner: return kMiddleInside;
      case Action::kGoalKick: return kLongInfront;
      case Action::kPuntKick: return kLongInstep;
      default: return kLongInside;
    }
  }

 private:
  PesState& s_;
  uint64_t at_;
};

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline float FieldAt(uint64_t what) { return At<float>(At<uint64_t>(Main() + kMainField) + what); }

}  // namespace pes::kick
