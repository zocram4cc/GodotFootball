// Where PES asks how far the helper stands and what a place costs: reads what support.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-off-ball.md 4, pes-re-tactics.md 4.1.
#include <cmath>

#include "../angles.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "support.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X) X(1405E0010) X(1405DFE40) X(1405DFC70) X(140439E50) X(140A716C0) X(140A715D0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

namespace support = pes::support;
using namespace pes::shape;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Of the one who looks after support.
constexpr uint64_t kCarrier = 0x40C, kKeepsFarPlace = 0x6C5, kHelper = 0x7B4;
// In the copy of the team.
constexpr uint64_t kKinds = 0x3FB8, kSentUpFront = 0x3EF8, kCountedBefore = 0x7DA0;  // INF, the last
constexpr int kCentreBack = 1;

constexpr uint64_t kTeamHeading = 0x250, kTeamKeptDistances = 0x2A0, kOrdersBytes = 0x40;
constexpr int kActionStays = 1;  // INF

// PES's map: how near mates and opponents are to each of 70 by 45 places, layer upon layer.
constexpr uint64_t kMaps = 0x26020, kMapBytes = 0x62700;
enum Layer { kScreenedByMan = 12, kAllMates = 0x21, kAllScreens = 0x22, kAllOpponents = 0x23, kAllLanes = 0x24 };  // 0 to 10 each man of the team

support::Coach CoachOf(PesState& s, const Shape& shape) {
  return {.support_range = shape.Setting(kSupportRange), .long_pass = shape.Setting(s, kBuildUp) == 0};
}
support::Lines LinesOf(const Shape& shape) {
  return {.our_back_line = shape.Direction() * At<float>(shape.analysis + kDefenceLines + kLinesBytes * shape.side),
          .their_offside_line = shape.Direction() * At<float>(shape.analysis + kOffsideLines + kLinesBytes * Other(shape.side))};
}
support::Wishes WishesOf(PesState& s, const Shape& shape) {
  const auto wish = [&](int which) { return Call<int32_t>(s, pes_fn_1405E0010, AddressOf(shape), which) != 0; };
  return {wish(0), wish(1), wish(2)};
}

// (the shape, the copy of the team, a man's place in the team, the bearing to him, -, -, does he come close): xmm0
void DistanceOfTheHelper(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const int place = int32_t(s.gpr[R8]);
  const float bearing = At<float>(s.gpr[R9]);
  const bool comes_close = At<uint8_t>(s.gpr[RSP] + 0x38) != 0;
  if (place < kTeamSize && At<int32_t>(shape.team + kTeamActions + 4 * place) == kActionStays)
    if (const float kept = At<float>(shape.team + kTeamKeptDistances + kOrdersBytes * place); kept != 0) return s.set_x_f32(0, kept);

  constexpr float kHalfTurn = 180;
  constexpr uint64_t kAcross = 8;
  const float attack = At<float>(shape.team + kTeamHeading);
  const float distance = support::HelpersDistance({
      .coach = CoachOf(s, shape),
      .lines = LinesOf(shape),
      .ball_x = shape.Direction() * At<float>(shape.analysis + kSeenBall),
      .ball_from_middle = std::abs(At<float>(shape.analysis + kSeenBall + kAcross)),
      .ball_height = At<Vec3>(Call<uint64_t>(s, pes_fn_140A57800, shape.ball)).y,
      .from_attack = pes::AngleBetween(pes::Wrapped(attack), pes::Wrapped(bearing)),
      .from_own_goal = std::abs(pes::Signed(bearing - pes::Wrapped(attack + kHalfTurn))),
      .box = shape.OfPitch(kPitchBox),
      .box_side = shape.OfPitch(kPitchBoxAcross),
      .touch_line = shape.OfPitch(kPitchTouchLine),
      .wishes = WishesOf(s, shape),
      .comes_close = comes_close,
      .in_play = shape.InPlay(),
  });
  s.set_x_f32(0, distance);
}

class Judging {
 public:
  Judging(PesState& s, uint64_t manager, const Shape& shape, uint64_t copy, uint32_t man, uint32_t cell_x, uint32_t cell_z)
      : s_(s), manager_(manager), shape_(shape), copy_(copy), man_(man), place_(PlaceOf(man)), carrier_(At<uint32_t>(manager + kCarrier)),
        cell_x_(cell_x), cell_z_(cell_z) {}

  float Cost(bool counts_all) {
    const Vec3 carrier_at = SoonAt(carrier_), man_at = SoonAt(man_);
    const float x = man_at.x - carrier_at.x, z = man_at.z - carrier_at.z;
    support::Place place{
        .coach = CoachOf(s_, shape_),
        .lines = LinesOf(shape_),
        .wishes = WishesOf(s_, shape_),
        .counts_all = counts_all,
        .mans_x = shape_.Direction() * man_at.x,
        .from_carrier_squared = z * z + x * x,
        .keeps_far_place = At<uint8_t>(manager_ + kKeepsFarPlace + place_) != 0,
        .is_alone_for_tiki_taka = shape_.Told(s_, kTikiTaka) && IsAlone(),
        .mates = Map(kAllMates),
        .himself = Map(place_),
        .carrier = Map(PlaceOf(carrier_)),
        .all = {},
    };
    if (counts_all)
      place.all = {
          .ball_height = At<Vec3>(shape_.ball).y,
          .is_the_helper = At<uint32_t>(manager_ + kHelper) == man_,
          .screened = Map(kAllScreens),
          .screened_by_himself = Map(kScreenedByMan + place_),
          .opponents = Map(kAllOpponents),
          .lanes = Map(kAllLanes),
          .is_centre_back = At<int32_t>(copy_ + kKinds + 4 * place_) == kCentreBack && At<uint32_t>(copy_ + kSentUpFront) != man_,
          .counted_before = At<int32_t>(copy_ + kCountedBefore + 4 * place_) != 0,
          .from_carriers_look = FromCarriersLook(carrier_at, man_at),
      };
    return support::CostOf(place);
  }

 private:
  static int PlaceOf(uint32_t player) { return IsPlayer(player) ? int(player) % kTeamSize : 0; }
  uint64_t TheMap() const { return shape_.analysis + kMaps + kMapBytes * shape_.side; }
  float Map(int layer) { return Call<float>(s_, pes_fn_140A716C0, TheMap(), cell_x_, cell_z_, layer); }

  // Where he will be in a moment.
  Vec3 SoonAt(uint32_t player) {
    Vec3 at;
    Call(s_, pes_fn_1405DFE40, AddressOf(at), AddressOf(shape_), player);
    return at;
  }

  float FromCarriersLook(const Vec3& carrier_at, const Vec3& man_at) {
    float look, bearing;
    Call(s_, pes_fn_1405DFC70, AddressOf(look), AddressOf(shape_), carrier_);
    Call(s_, pes_fn_140439E50, AddressOf(bearing), AddressOf(carrier_at), AddressOf(man_at));
    return std::abs(pes::Signed(bearing - look));
  }

  bool IsAlone() {
    Vec3 cell;
    Call(s_, pes_fn_140A715D0, TheMap(), AddressOf(cell), shape_.pitch, cell_x_, cell_z_);
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = shape_.Player(i);
      if (!shape_.IsOnThePitch(i) || mate == man_) continue;
      const Vec3 at = SoonAt(mate);
      const float x = at.x - cell.x, z = at.z - cell.z, near = mate == carrier_ ? support::kCarrierNear_m : support::kMateNear_m;
      if (near * near > z * z + x * x) return false;
    }
    return true;
  }

  PesState& s_;
  uint64_t manager_;
  const Shape& shape_;
  uint64_t copy_;
  uint32_t man_;
  int place_;
  uint32_t carrier_, cell_x_, cell_z_;
};

// (the one who looks after support, the shape, the copy of the team, the man, the place's column and row on the map, -, does everything count): xmm0
void CostOfThePlace(PesState& s) {
  const uint64_t rsp = s.gpr[RSP];
  const uint32_t column = At<uint16_t>(rsp + 0x28), row = At<uint16_t>(rsp + 0x30);
  const bool counts_all = At<uint8_t>(rsp + 0x40) != 0;
  s.set_x_f32(0, Judging(s, s.gpr[RCX], At<Shape>(s.gpr[RDX]), s.gpr[R8], uint32_t(s.gpr[R9]), column, row).Cost(counts_all));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405E0C60, DistanceOfTheHelper)
PES_REPLACE_ANSWERS_A_FLOAT(1405E05C0, CostOfThePlace)
