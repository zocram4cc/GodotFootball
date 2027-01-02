// Between PES's match and cover.hpp: the pass that gives the cover orders (0x1406315B0, from 0x140535C60 every fourth frame), and the two of its
// questions PES asks elsewhere too (0x140630150, 0x14062ACF0). docs/re/pes-re-defensive-shape.md 4 and 15.
#include "../pes_replace.hpp"
#include "cover.hpp"

namespace pes::defender_cover {

using namespace pes::defence;

namespace {

constexpr uint64_t kTeamQueuedOrders = 0x278;  // an order that waits, a slot of kOrderPlaceBytes a man
constexpr int kToggleCover = 0x13;             // a switch of the program's, always on
constexpr int kRestartOfOurKeeper = 4, kEventOfARestart = 3;  // INF
constexpr uint32_t kPenaltyAreaBit = 10;       // of 0x140A72E70: the ball is in our penalty area

}  // namespace

Covering::Covering(PesState& s, const Context& context)
    : Match(s, context.teams, context.side),
      context_(context),
      team_(TeamOf(context.side)),
      forward_(float(At<int8_t>(team_ + kTeamForward))) {}

const Settings& Covering::Set() {
  if (!settings_) settings_ = &At<Settings>(pes::Call<uint64_t>(s_, pes_fn_141E5D4C0, context_.constants, kCoverTable));
  return *settings_;
}

float Covering::DistanceToBall(uint32_t player) const { return std::sqrt(At<Distances>(analysis_ + kAnalysisBallDistances).Squared(player)); }

float Covering::RawBearing(float from_x, float from_z, float to_x, float to_z) {
  if (to_z == from_z && to_x == from_x) return 0;
  constexpr float kFullTurnRadians = 6.2831855f, kDegrees = 57.295776f;  // PES's floats, not the nearest to 180 / pi
  float radians = pes::Call<float>(s_, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
  if (0.0f > radians) radians += kFullTurnRadians;
  return radians * kDegrees;
}

bool Covering::IsOnTheBallSide(int number, bool strict) { return pes::Call<bool>(s_, pes_fn_1406405C0, teams_, team_ + kTeamShape, Player(number), int(strict)); }

int Covering::AreaOf(const Vec3& point) { return pes::Call<int32_t>(s_, pes_fn_140A4F1E0, AddressOf(point), int(uint8_t(At<int8_t>(team_ + kTeamForward)))); }

void Covering::Run(CoverMemory& memory, uint64_t working) {
  for (int k = 0; k < kTeamSize; ++k) {
    if (At<int32_t>(working + kTeamOrders + 4 * k) == kCover) pes::Call(s_, pes_fn_140A40820, working, k);
    if (At<int32_t>(working + kTeamQueuedOrders + kOrderPlaceBytes * k) == kCover) {
      pes::Call(s_, pes_fn_140A42B80, working, k, 0);
      const Vec3 nowhere;
      pes::Call(s_, pes_fn_140A42B50, working, k, AddressOf(nowhere));
    }
  }
  if (!pes::Call<bool>(s_, pes_fn_140CA1A50, kToggleCover)) return;
  // Forgotten, but for the seed's x, which PES leaves as it was.
  const auto forget = [&memory] {
    Cover none;
    none.seed.x = memory.last.seed.x;
    memory.last = none;
  };
  if (Play() != kInPlay) return forget();
  const uint64_t event = Event(0);
  if (At<int32_t>(event + kEventRestartKind) == kRestartOfOurKeeper && At<int32_t>(event + kEventType) == kEventOfARestart) {
    const Vec3& ball = BallToMeet();
    const int8_t forward = At<int8_t>(team_ + kTeamForward);
    const uint32_t areas = pes::Call<uint32_t>(s_, pes_fn_140A72E70, At<uint64_t>(Main() + kMainField), ball.x, ball.z, AddressOf(forward));
    if (areas >> kPenaltyAreaBit & 1) return;  // the record keeps what it had
  }
  if (At<uint8_t>(working + kTeamHasTheBall)) return forget();

  // The man covered: the one who faces the carrier, or else the one who goes for the ball.
  uint32_t facing = kNoMan, going = kNoMan;
  for (int k = 0; k < kTeamSize; ++k) {
    if (At<uint32_t>(team_ + kTeamGoesForTheBall) == Player(k))
      going = k;
    else if (At<int32_t>(team_ + kTeamOrders + 4 * k) == kMatchUp)
      facing = k;
  }
  Cover cover;
  cover.covered = int32_t(facing != kNoMan ? facing : going);
  if (uint32_t(cover.covered) == kNoMan) return forget();

  cover.well_placed = IsWellPlaced(Player(cover.covered), memory.last.well_placed);
  cover.seed = SeedPoint(cover);
  cover.line = LineToCover(cover, memory.last.line);
  cover.on = IsOn(cover, memory.last.on);
  if (cover.on) {
    SetPlaces(cover);
    for (int i = 0; i < kPlaces; ++i) TurnTheInnerMan(cover, i);
    cover.open = OpenPlaces(cover, memory.last.open);
    Fill(memory, cover);
    Remember(memory, cover);
    GiveTheOrders(memory, cover, working);
  }
  memory.last = cover;
}

void Covering::GiveTheOrders(const CoverMemory& memory, Cover& cover, uint64_t working) {
  for (int i = 0; i < kPlaces; ++i) {
    const int man = cover.men[i];
    if (uint32_t(man) == kNoMan) continue;
    const int order = At<int32_t>(working + kTeamOrders + 4 * man);
    if (order != kCover && order != kMark && !pes::Call<bool>(s_, pes_fn_140A40000, order, int(kCover), Player(man), working)) continue;
    if (memory.waits[i] > 0) continue;  // the change has to wait

    KeepHisWidth(cover, i);
    StayByTheLine(cover, i);
    StayInTheMiddle(Player(man), cover.places[i]);
    SlideWithHisMan(cover, i);

    const Vec3 spot = Own(cover.places[i]);  // back into the world
    if (At<int32_t>(working + kTeamOrders + 4 * man) == kMark) {  // a marker finishes his mark first
      pes::Call(s_, pes_fn_140A42B80, working, man, int(kCover));
      pes::Call(s_, pes_fn_140A42B50, working, man, AddressOf(spot));
    } else {
      pes::Call(s_, pes_fn_140A42940, working, man, int(kCover));
      pes::Call(s_, pes_fn_140A42A40, working, man, AddressOf(spot));
    }
    pes::Call(s_, pes_fn_140A42A30, working, man, i);
  }
}

}  // namespace pes::defender_cover

namespace {

using namespace pes::defender_cover;
using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifthArgument = 0x28;

// (record, context, working copy of the team). The arguments are taken before anything of PES's is asked: a call changes the registers.
void Run(PesState& s) {
  const uint64_t record = s.gpr[RCX], working = s.gpr[R8];
  const Context context = At<const Context>(s.gpr[RDX]);
  Covering(s, context).Run(At<CoverMemory>(record), working);
}

// (teams, constants, side, player, whether he was well placed)
void IsWellPlaced(PesState& s) {
  const Context context{s.gpr[RCX], s.gpr[RDX], int32_t(s.gpr[R8])};
  const uint32_t player = uint32_t(s.gpr[R9]);
  const bool was = At<uint8_t>(s.gpr[RSP] + kFifthArgument) != 0;
  s.gpr[RAX] = Covering(s, context).IsWellPlaced(player, was);
}

// (teams, side)
void LineOfCover(PesState& s) {
  const Context context{s.gpr[RCX], 0, int32_t(s.gpr[RDX])};
  s.set_x_f32(0, Covering(s, context).LineOfCover());
}

constexpr uint64_t kOrdersBytes = 4 * pes::defence::kTeamSize, kHistoriesBytes = pes::defence::kOrderHistoryBytes * pes::defence::kTeamSize,
                   kPlacesBytes = pes::defence::kOrderPlaceBytes * pes::defence::kTeamSize;

}  // namespace

PES_REPLACE(1406315B0, Run, {s.gpr[RCX], sizeof(CoverMemory)}, {s.gpr[R8] + pes::defence::kTeamOrders, kOrdersBytes},
            {s.gpr[R8] + pes::defence::kTeamOrderHistory, kHistoriesBytes}, {s.gpr[R8] + pes::defence::kTeamOrderPlaces, kPlacesBytes})
PES_REPLACE_ANSWERS(140630150, IsWellPlaced, 1)
PES_REPLACE_ANSWERS_A_FLOAT(14062ACF0, LineOfCover)
