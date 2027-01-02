// The table of a side's receivers for the man on the ball (0x14069A500): where each will be, how near the opponents will be to him, and who is
// nearest the ball. See README.md.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A48A10) X(141E532D0) X(140A63F80) X(140A8F890) X(140A48910) X(140A6E3C0) X(140A8F860) X(140474C40) X(14069A3E0) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::receiver_room::kNumbers;
using pes::receiver_room::Opponent;
using pes::receiver_room::Receiver;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainTeams = 0x270, kAnalysisOfMatchAi = 0x18, kBodyPosition = 0x55C, kBodyVelocity = 0x574,
                   kSettingsLead = 0x3C /* OPEN: ticks */, kBodyUnknown1 = 0x1;
constexpr uint64_t kAnalysisUnknown38 = 0x38, kAnalysisUnknown40 = 0x40;  // a line a side each, 0x14 bytes apart
constexpr uint64_t kOutTable = 0x4, kOutReceivers = 0xCC, kTableCounts = 0xB0, kTableRanks = 0xB2, kOutBytes = 0xCC + 11 * 0x170;
constexpr uint64_t kFrame = 0x138;
constexpr int kTeam = 11;

// Who is asking: PES's record.
struct Query {
  uint32_t on_ball, unknown_04;
  int32_t side;
  uint8_t unknown_0C[8];
  float way;  // +0x14: 1 or -1 (INF)
};

class Table {
 public:
  Table(PesState& s, uint64_t out, uint64_t match_ai, const Query& query, uint64_t settings)
      : s_(s), out_(out), match_ai_(match_ai), query_(query), settings_(settings), table_(out + kOutTable) {}

  void Fill() {
    const uint64_t analysis = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    const uint64_t main = Main();
    const int32_t side = query_.side;
    match_ = At<uint64_t>(main + kMainTeams);
    const uint64_t pitch = At<uint64_t>(main + kPitch);
    Ask(pes_fn_140A48A30, Main(), side);
    const uint64_t passer = Ask<uint64_t>(pes_fn_140A48A10, Main(), query_.on_ball);
    const float rate = Ask<float>(pes_fn_141E532D0);
    lead_ = At<int32_t>(settings_ + kSettingsLead);
    const int32_t least = int32_t(uint32_t(int64_t(rate * kNumbers.least_lead_s + 0.5f)));
    if (least > lead_) lead_ = least;
    Ask(pes_fn_140A63F80, match_ai_, query_.on_ball, 0);
    passer_at_ = At<Vec3>(passer + kBodyPosition);
    passer_at_.y = 0.0f;

    At<uint32_t>(out_) = query_.on_ball <= 21 ? query_.on_ball % kTeam : 0;
    for (int team = 0; team < 2; ++team) {
      At<uint8_t>(table_ + kTableCounts + team) = 0;
      for (int k = 0; k < kTeam; ++k) At<uint64_t>(table_ + 8 * (uint64_t(team) * kTeam + k)) = 255;
    }
    std::memset(reinterpret_cast<void*>(table_ + kTableRanks), 0x0A, 22);

    for (int k = 0; k < kTeam; ++k) {
      Receiver& r = At<Receiver>(out_ + kOutReceivers + sizeof(Receiver) * k);
      const int32_t n = query_.side * kTeam + k;
      if (OnPitch(n)) One(r, uint32_t(n), analysis, pitch);
      else Absent(r);
    }

    for (int j = 0; j < kTeam; ++j) {
      const int32_t m = Other() * kTeam + j;
      if (!OnPitch(m)) continue;
      const uint64_t best = Ask<uint64_t>(pes_fn_14069A3E0, out_, 255);
      Vec3 at = At<Vec3>(best + 0x40 + sizeof(Opponent) * j);
      List(m, Ask<float>(pes_fn_140A8F890, AddressOf(passer_at_), AddressOf(at)));
    }
    Ask(pes_fn_140A79640, table_, 0);
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  bool OnPitch(int32_t n) const { return uint32_t(n) <= 21 && At<uint8_t>(match_ + pes::shape::kMatchOnPitch + n) != 0; }
  int Other() const { return uint32_t(query_.side) <= 1 ? query_.side == 0 : 0; }
  void List(int32_t man, float away) {
    const uint64_t team = man >= kTeam;
    At<uint32_t>(table_ + 8 * (At<uint8_t>(table_ + kTableCounts + team) + team * kTeam)) = uint32_t(man);
    At<float>(table_ + 8 * (At<uint8_t>(table_ + kTableCounts + team) + team * kTeam) + 4) = away;
    ++At<uint8_t>(table_ + kTableCounts + team);
  }
  static Vec3 CarriedBy(uint64_t body, uint32_t ticks) {
    const float t = float(ticks);
    const Vec3 at = At<Vec3>(body + kBodyPosition), v = At<Vec3>(body + kBodyVelocity);
    return {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }

  void One(Receiver& r, uint32_t n, uint64_t analysis, uint64_t pitch) {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), n);
    r.there = 1;
    const bool on_ball = n == query_.on_ball;
    r.at = on_ball ? passer_at_ : CarriedBy(body, uint32_t(lead_));
    if (n != query_.on_ball) List(int32_t(n), Ask<float>(pes_fn_140A8F890, AddressOf(passer_at_), AddressOf(r.at)));

    // The rings grow toward one end of the pitch.
    const float way = query_.way, depth = way * r.at.x, half = At<float>(pitch + pes::shape::kPitchGoalLine);
    const uint64_t lines = analysis + pes::shape::kLinesBytes * int64_t(query_.side);
    const float at_40 = way * At<float>(lines + kAnalysisUnknown40), at_38 = way * At<float>(lines + kAnalysisUnknown38);
    float full = half / -kNumbers.third_of_half, none = half / kNumbers.third_of_half;
    full = full < at_40 ? full : at_40;
    none = none > at_38 ? none : at_38;
    float ring = pes::receiver_room::Ramp(depth, full, none);
    ring += ring;
    r.within[0] = r.within[1] = r.within[2] = 0;
    ring += kNumbers.room_least_m;
    r.ring_m[0] = ring;
    const float second = ring * kNumbers.second_ring + ring;
    r.ring_m[1] = second;
    r.ring_m[2] = ring + ring + second;

    for (int j = 0; j < kTeam; ++j) Against(r, r.opponents[j], j, n, body);

    r.room = pes::receiver_room::Room(r.within);
    if (n == query_.on_ball) r.room = pes::receiver_room::Hemmed(r.room, r.within);
    pes::receiver_room::Count(r);
  }

  void Against(Receiver& r, Opponent& o, int j, uint32_t n, uint64_t body) {
    const int32_t m = Other() * kTeam + j;
    o.there = 0;
    o.away_m = o.bearing = 0.0f;
    o.lead = 0;
    At<uint32_t>(AddressOf(o.at)) = 0;
    At<uint64_t>(AddressOf(o.at) + 4) = 0;
    if (!OnPitch(m)) return;
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), m);
    const uint64_t state = Ask<uint64_t>(pes_fn_140A48910, Main(), m);
    if (Ask<bool>(pes_fn_140A6E3C0, state) || At<uint8_t>(state + kBodyUnknown1) == 87) return;
    o.there = 1;
    float share = 1.0f;
    if (n == query_.on_ball)
      share = pes::receiver_room::CarriedOn(Ask<float>(pes_fn_140A8F860, his + kBodyPosition, body + kBodyPosition));
    o.lead = uint32_t(int64_t(float(uint32_t(lead_)) * share));
    o.at = CarriedBy(his, o.lead);
    o.away_m = Ask<float>(pes_fn_140A8F860, AddressOf(r.at), AddressOf(o.at));
    float angle = 0.0f;
    o.bearing = At<float>(Ask<uint64_t>(pes_fn_140474C40, AddressOf(r.at), AddressOf(angle), AddressOf(o.at)));
    for (int ring = 0; ring < 3; ++ring)
      if (r.ring_m[ring] > o.away_m) ++r.within[ring];
  }

  // The counts of calls are all cleared with the rest.
  static void Absent(Receiver& r) {
    r.there = 0;
    r.room = 3;
    r.ring_m[0] = r.ring_m[1] = r.ring_m[2] = 0.0f;
    r.calls_0 = r.calls_to_1 = r.calls_to_2 = r.calls_3 = 0;
    r.within[0] = r.within[1] = r.within[2] = 0;
    for (Opponent& o : r.opponents) {
      o.there = 0;
      o.away_m = o.bearing = 0.0f;
      o.lead = 0;
      At<uint64_t>(AddressOf(o.at)) = 0;
      At<uint32_t>(AddressOf(o.at) + 8) = 0;
    }
  }

  PesState& s_;
  const uint64_t out_, match_ai_;
  const Query& query_;
  const uint64_t settings_, table_;
  uint64_t match_ = 0;
  int32_t lead_ = 0;
  Vec3 passer_at_{};
};

// (table, match AI, query, settings)
void FillReceivers(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], out = s.gpr[RCX], match_ai = s.gpr[RDX], query = s.gpr[R8], settings = s.gpr[R9];
  s.gpr[RSP] = rsp - kFrame;
  Table(s, out, match_ai, At<Query>(query), settings).Fill();
  s.gpr[RSP] = rsp;
}

}  // namespace

PES_REPLACE(14069A500, FillReceivers, {s.gpr[RCX], kOutBytes})
