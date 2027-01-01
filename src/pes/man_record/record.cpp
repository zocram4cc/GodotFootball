// UNPROVEN: not built, not compared. The order of the writes and questions is PES's.
#include "record.hpp"

#include <cmath>

#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48910) X(140A6CA10) X(140A76240) X(140A51320) X(140A48A30) X(140A6E5E0) X(140A3E190) X(140A48A10) X(140A6E1E0) X(1414C0D60)       \
  X(140A59270) X(140A58310) X(140A6E6B0) X(140439EF0) X(140A489F0) X(140A596F0) X(140A627E0) X(140A92D40) X(140481B00) X(140A60530)       \
  X(140A62EE0) X(140A6CBD0) X(140A63F60) X(140A6DD30) X(140A6E3F0) X(140A639A0) X(140A57800) X(14043A0A0) X(140A4FF30) X(140A62EA0)       \
  X(140A6E340) X(140A58320) X(140A592A0) X(140A58F50) X(14050F560) X(140A58F40) X(14092FF60) X(14092BD60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::man_record {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

// of the brain
constexpr uint64_t kBrainMan = 0x18, kBrainPlace = 0x624, kBrainPlaceZ = 0x62C, kBrainFacing = 0x61C, kBrainState = 0x698, kBrainTeams = 0x7E0,
                   kBrainSensor = 0xC8;
// of the teams, the man's motion and body, the pads
constexpr uint64_t kTeamsEvents = 0xE0, kMainPads = 0x180, kPadBytes = 0x74, kPadOff = 0x0D, kPadMan = 0x20;
constexpr uint64_t kMotionFacingAt = 0x554, kMotionNear = 0x610, kMotionNearShare = 0x63C, kMotionNearSet = 0x661;
constexpr uint64_t kTeamMarksByte = 0x558, kTeamMan = 0x78, kTeamNumbers = 0xA2A0;
constexpr int kPads = 24;
constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;
constexpr float kNearFrom = 0.23000000417232513f;  // of the share of a man near him

constexpr bool In(uint32_t value, std::initializer_list<uint32_t> list) {
  for (uint32_t v : list)
    if (v == value) return true;
  return false;
}

struct Frame {
  PesState& s;
  uint64_t brain, record;

  template <class T>
  T& B(uint64_t at) const { return At<T>(brain + at); }
  template <class T>
  T& R(uint64_t at) const { return At<T>(record + at); }
  uint32_t Man() const { return B<uint32_t>(kBrainMan); }
  uint64_t Teams() const { return B<uint64_t>(kBrainTeams); }
  static int SideOf(int32_t man) { return man >= 11 && man < 22; }
  uint32_t Tick() const { return At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame); }
  uint64_t Body(uint32_t man) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); }
  uint64_t Team(int side) const { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
  float Turned(uint64_t facing, float angle) const { return pes::CallFromPesFrame<float>(s, pes_fn_140481B00, facing, angle); }
  float AngleTo(uint64_t from, uint64_t to) const { return pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, from, to); }
  // The angle of the way from (fx, fz) to (tx, tz) in degrees; 0 for the same point.
  float Bearing(float fx, float fz, float tx, float tz) const {
    if (tz == fz && tx == fx) return 0.0f;
    float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, tx - fx, tz - fz);
    if (0.0f > a) a += kTurn;
    return a * kDegrees;
  }
  // The man's pad is there and in use.
  bool HasPad(uint32_t man) const {
    if (man > 21) return false;
    const uint64_t pads = At<uint64_t>(Main() + kMainPads);
    for (int i = 0; i < kPads; ++i)
      if (At<uint32_t>(pads + kPadBytes * i + kPadMan) == man) return At<uint8_t>(pads + kPadBytes * i + kPadOff) == 0;
    return false;
  }
  // The man with the ball, else the one the other side's record names.
  uint32_t Other() const {
    uint32_t man = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, Teams(), 0);
    if (man > 21) man = At<uint32_t>(Team(SideOf(int32_t(Man())) ^ 1) + kTeamMan);
    return man;
  }
  // How far the other man must turn: to where the motion came from, or to the man himself.
  float TurnOfOther(uint64_t me, uint64_t him, uint64_t motion) const {
    float came[4] = {};
    *reinterpret_cast<Vec3*>(came) = At<Vec3>(motion + 0x64);
    const Vec3& at = At<Vec3>(me + kMotionPosition);
    const float back = Bearing(came[0], came[2], at.x, at.z);
    const float to_me = AngleTo(him + kMotionPosition, me + kMotionPosition);
    const float a = Turned(him + kMotionFacingAt, back), b = Turned(him + kMotionFacingAt, to_me);
    return a < b ? a : b;
  }
  uint32_t ManOfEvent(uint64_t events, int back) const {
    const uint64_t e = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, back);
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, Teams(), At<uint64_t>(e + 4));
  }
  void AskNumberOfEvent(uint64_t events) const {  // PES asks and drops the answer
    const uint64_t e = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    uint32_t cell[4] = {At<uint32_t>(e + 4), At<uint32_t>(e + 8)};
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A60530, AddressOf(cell)))
      pes::CallFromPesFrame(s, pes_fn_140A62EE0, Teams(), cell[0], cell[1]);
  }

  void Copy(uint64_t motion) {
    R<uint8_t>(0x44) = B<uint8_t>(0x4BE4);
    R<uint32_t>(0x48) = B<uint32_t>(0x546C);
    R<uint8_t>(0x4C) = B<uint8_t>(0xC6B5);
    R<uint8_t>(0x45) = B<uint8_t>(0xC697);
    R<Vec3>(0x12BC) = B<Vec3>(0xC6A0);
    R<uint32_t>(0x12AC) = B<uint32_t>(0xC69C);
    R<Vec3>(0x12B0) = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, brain + kBrainSensor));
    R<uint32_t>(0x14) = B<uint32_t>(0xBE24);
    R<uint32_t>(0x20) = B<uint32_t>(0xBE20);
    R<uint32_t>(0x2C) = B<uint32_t>(0xAD3C);
    R<uint8_t>(0x56) = B<uint8_t>(0xC6B4);
    R<uint8_t>(0x57) = B<uint8_t>(0xC76C);

    const int32_t phase = pes::CallFromPesFrame<int32_t>(s, pes_fn_140A51320, Teams());
    if (phase > 3) {
      if (B<uint32_t>(0xB5AC) == 0x36) {
        const uint32_t slot = Man() <= 21 ? Man() % 11 : 0;
        const uint64_t team = Team(SideOf(int32_t(Man())));
        R<uint32_t>(0x50) = slot < 11 ? At<uint32_t>(team + kTeamMarksByte + 4 * uint64_t(slot)) : 0xFF;
      } else {
        R<uint32_t>(0x50) = 0xFF;
      }
    }
    if (phase == 0)
      R<uint8_t>(0x1470) = 0;
    else if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, int(At<int8_t>(motion + 1))) && At<uint8_t>(motion + 0x38) == 4)
      R<uint8_t>(0x1470) = 1;
  }

  void States() {
    const uint64_t events = At<uint64_t>(Teams() + kTeamsEvents);
    const uint64_t e = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    if (At<int32_t>(e + 4) != SideOf(int32_t(Man()))) R<uint8_t>(0x1470) = 0;

    if (At<uint32_t>(Body(Man()) + 0x5D0) == B<uint32_t>(kBrainState))
      ++R<uint32_t>(0x146C);
    else
      R<uint32_t>(0x146C) = 0;

    R<uint8_t>(0x35) = 0;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E1E0, B<uint32_t>(0xAD3C))) {
      const uint32_t how = B<uint32_t>(0xAD94);
      if (how == 0)
        R<uint32_t>(0x2C) = 0;
      else if (how == 4)
        R<uint8_t>(0x35) = 1;
    }
    if (R<uint32_t>(0x14) != 0x12) {
      R<uint32_t>(0x24) = 0x97;
      R<uint8_t>(0x28) = 0;
    }
    if (B<uint32_t>(0xAD3C) == 0x12) {
      const uint32_t value = B<uint32_t>(0xB57C);
      R<uint32_t>(0x30) = value;
      const uint8_t flag = B<uint8_t>(0xB580);
      R<uint8_t>(0x34) = flag;
      R<uint8_t>(0x28) = flag;
      R<uint32_t>(0x24) = value;
    } else {
      R<uint32_t>(0x30) = 0x97;
      R<uint8_t>(0x34) = 0;
    }
    if (const uint8_t count = R<uint8_t>(0x60); count != 0) {
      const float left = R<float>(0x5C);
      R<uint8_t>(0x60) = uint8_t(count - 1);
      if (left == 0.0f) {
        R<uint8_t>(0x58) = 0;
        R<float>(0x5C) = -1.0f;
      }
    }

    R<uint8_t>(0x1457) = 0;
    R<uint8_t>(0x1401) = 0;
    const uint32_t state = B<uint32_t>(kBrainState);
    if (state == 5) {
      R<uint8_t>(0x1454) = B<uint8_t>(0xD2A4);
      R<uint8_t>(0x1456) = 0;
      R<uint8_t>(0x1457) = B<uint8_t>(0xD2AC);
      R<uint32_t>(0x1458) = B<uint32_t>(0xF724);
      R<uint8_t>(0x1455) = pes::CallFromPesFrame<uint8_t>(s, pes_fn_1414C0D60, brain + 0xD240);
      R<Vec3>(0x145C) = B<Vec3>(0xFDBC);
    } else if (state == 0x33) {
      R<uint8_t>(0x1401) = B<uint32_t>(0xFF54) == 0;
      R<uint8_t>(0x1402) = B<uint8_t>(0xFFC8) == 1;
    }
  }

  // A pad's aim, held for 20 frames.
  void Aim() {
    if (R<int32_t>(0x130) > 0) --R<int32_t>(0x130);
    if (!HasPad(Man())) return;
    const uint32_t state = B<uint32_t>(kBrainState);
    float cell[4] = {};
    if (state == 2) {
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A6E6B0, brain + kBrainSensor)) return;
      cell[0] = AngleTo(brain + kBrainPlace, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, brain + kBrainSensor));
      pes::CallFromPesFrame(s, pes_fn_140A59270, record, AddressOf(cell));
    } else {
      if (state - 0x33 > 1) return;
      pes::CallFromPesFrame(s, pes_fn_140A59270, record, brain + 0xAD00);
      if (!(pes::CallFromPesFrame<float>(s, pes_fn_140A58310, record) >= 0.0f)) return;
    }
    R<int32_t>(0x130) = 0x14;
  }

  // Motion kinds 11 to 13: whether the pad's man does it, and whom he has to turn from.
  void Turn(uint64_t motion) {
    const uint64_t man_record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), Man());
    const int32_t kind = At<int8_t>(motion + 1);
    if (uint32_t(kind - 0xB) > 2) {
      pes::CallFromPesFrame(s, pes_fn_140A596F0, record, 0);
      return;
    }
    if (!HasPad(Man()))
      pes::CallFromPesFrame(s, pes_fn_140A596F0, record, 0);
    else if (At<int32_t>(man_record + 0x2C) == kind)
      pes::CallFromPesFrame(s, pes_fn_140A596F0, record, 1);
    if (R<uint32_t>(0x1478) <= 21) return;
    const uint32_t other = Other();
    if (other > 21) return;
    const uint64_t me = Body(Man()), him = Body(other);
    const float turn = TurnOfOther(me, him, motion);
    R<uint32_t>(0x1478) = other;
    R<float>(0x12A0) = turn;
  }

  // The man who is near him (0x140A6DD30), of the other side: kept from when it began.
  void Near(uint64_t motion) {
    const uint64_t events = At<uint64_t>(Teams() + kTeamsEvents);
    const uint64_t body = Body(Man());
    const uint64_t near = body + kMotionNear;
    const float share = pes::CallFromPesFrame<float>(s, pes_fn_140A6DD30, Man(), Teams(), near);
    const int side = SideOf(int32_t(Man()));
    const auto close = [&] {
      return At<uint32_t>(near) <= 21 && At<float>(body + kMotionNearShare) > (kNearFrom - share) + (kNearFrom - share) &&
             At<uint8_t>(body + kMotionNearSet) != 0;
    };
    if (close() && SideOf(At<int32_t>(near)) != side) {
      if (R<uint32_t>(0x1474) != 0) return;
      R<uint32_t>(0x1474) = Tick();
      const uint32_t who = At<uint32_t>(near);
      R<uint32_t>(0x1478) = who;
      if (who <= 21) R<Vec3>(0x1480) = At<Vec3>(Body(who) + kMotionPosition);
      const uint64_t me = Body(Man());
      const uint32_t now = At<uint32_t>(me + kMotionNear);
      if (now > 21) return;
      const uint64_t him = Body(now);
      const float turn = Turned(him + kMotionFacingAt, AngleTo(him + kMotionPosition, me + kMotionPosition));
      if (turn > R<float>(0x12A0) || R<uint32_t>(0x1478) != At<uint32_t>(me + kMotionNear)) R<float>(0x12A0) = turn;
      return;
    }

    AskNumberOfEvent(events);
    const uint32_t who = At<uint32_t>(near);
    if (who <= 21 && At<uint8_t>(body + kMotionNearSet) != 0 && int(int32_t(who) >= 11) != side && R<uint32_t>(0x1474) == 0 &&
        At<float>(body + kMotionNearShare) > (kNearFrom - share) + (kNearFrom - share)) {
      if (R<uint32_t>(0x147C) > Tick()) return;
      const uint64_t him = Body(who);
      const float turn = Turned(him + kMotionFacingAt, AngleTo(him + kMotionPosition, body + kMotionPosition));
      if (turn > R<float>(0x12A0) || R<uint32_t>(0x1478) != At<uint32_t>(near)) R<float>(0x12A0) = turn;
      R<uint32_t>(0x1478) = At<uint32_t>(near);
      return;
    }

    const uint32_t other = Other();
    if (other > 21 || other != R<uint32_t>(0x1478)) return;
    const float turn = TurnOfOther(body, Body(other), motion);
    if (turn > R<float>(0x12A0)) R<float>(0x12A0) = turn;
  }

  void Ball(uint64_t motion) {
    const uint64_t events = At<uint64_t>(Teams() + kTeamsEvents);
    const uint64_t e = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    uint32_t cell[4] = {At<uint32_t>(e + 4), At<uint32_t>(e + 8)};
    uint32_t who = 0xFF;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A60530, AddressOf(cell)))
      who = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62EE0, Teams(), cell[0], cell[1]);
    float from[4] = {}, to[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140A6CBD0, e + 0x5C, AddressOf(from));
    pes::CallFromPesFrame(s, pes_fn_140A6CBD0, e + 0x56, AddressOf(to));
    const float x = to[0] - from[0], y = to[1] - from[1], z = to[2] - from[2];
    if (Man() == who && R<uint32_t>(0x1474) == 0 && R<uint32_t>(0x149C) == 0 &&
        std::sqrt(y * y + x * x + z * z) > 2.222222328186035f && At<uint32_t>(e + 0x10) == Tick()) {
      R<uint8_t>(0x148C) = 1;
      R<uint16_t>(0x148E) = At<uint16_t>(motion + 0x18);
    }

    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63F60, Teams(), Man(), 1)) {
      if (R<uint32_t>(0x147C) == 0) R<uint32_t>(0x147C) = Tick();
      Near(motion);
    } else if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A63F60, Teams(), Man(), 0)) {
      R<uint32_t>(0x1474) = 0;
      R<uint64_t>(0x1478) = 0xFF;
      R<float>(0x12A0) = -1.0f;
    }
  }

  void Ways() {
    const Vec3 at{B<float>(kBrainPlace), 0, B<float>(kBrainPlaceZ)};
    const bool first = pes::CallFromPesFrame<bool>(s, pes_fn_140A6E3F0, R<uint32_t>(0x14));
    const float to_z = first ? B<float>(0xBE48) : B<float>(0xBBCC), to_x = first ? B<float>(0xBE40) : B<float>(0xBBC4);
    R<float>(0x18) = Bearing(at.x, at.z, to_x, to_z);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140A6E3F0, R<uint32_t>(0x2C)))
      R<float>(0x38) = Bearing(B<float>(kBrainPlace), B<float>(kBrainPlaceZ), B<float>(0xAD58), B<float>(0xAD60));
    else
      R<uint32_t>(0x38) = B<uint32_t>(kBrainFacing);
  }

  void Held(uint32_t who) {
    R<uint32_t>(0x149C) = Tick();
    R<uint32_t>(0x14A0) = who;
  }

  // The near man once more, for the record of the man who takes the ball from him.
  void Taken() {
    const uint64_t events = At<uint64_t>(Teams() + kTeamsEvents);
    const uint64_t body = Body(Man());
    const uint64_t near = body + kMotionNear;
    const uint32_t who = At<uint32_t>(near);
    if (who > 21 || At<uint8_t>(body + kMotionNearSet) == 0) {
      R<uint32_t>(0x149C) = 0;
      R<uint32_t>(0x14A0) = 0xFF;
      return;
    }
    if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A639A0, Teams(), Man(), who)) return;
    const float share = pes::CallFromPesFrame<float>(s, pes_fn_140A6DD30, Man(), Teams(), near);
    const float to_him = AngleTo(body + kMotionPosition, Body(who) + kMotionPosition);
    const uint64_t ball = At<uint64_t>(Main() + kMainBall);
    const float to_ball =
        AngleTo(body + kMotionPosition, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
    const float apart = std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_ball, to_him));
    if (At<uint32_t>(near) > 21) return;
    const float least = (kNearFrom - share) + (kNearFrom - share);
    if (!(At<float>(body + kMotionNearShare) > least) || At<uint8_t>(body + kMotionNearSet) == 0) return;
    if (int(int32_t(who) >= 11) == SideOf(int32_t(Man())) || R<uint32_t>(0x149C) != 0 || !(160.0f > apart)) return;
    if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A4FF30, Teams(), who, 1.5f, 1) != Man()) {
      if (At<uint32_t>(near) <= 21 && At<float>(body + kMotionNearShare) > least) Held(who);
      return;
    }
    const uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, Teams(), 0);
    const uint32_t last = ManOfEvent(events, 0), before = ManOfEvent(events, 1);
    if (carrier != 0xFF) {
      if (who == carrier) Held(who);
    } else if (who == last && before != Man()) {
      Held(who);
    }
  }

  void Last(uint64_t motion) {
    if (R<uint8_t>(0x148C) == 1) {
      const uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, Teams(), 0);
      if (uint8_t(At<uint8_t>(motion + 1) - 0x10) > 1 && ((At<uint32_t>(motion + 8) >> 16) & 1) == 0 &&
          At<uint16_t>(motion + 0x18) != R<uint16_t>(0x148E) && !(carrier == Man() && At<uint8_t>(motion + 0x3C) == 0xD)) {
        R<uint8_t>(0x148C) = 0;
        R<uint16_t>(0x148E) = 0;
      }
    }

    R<uint32_t>(0x1C) = In(R<uint32_t>(0x14), {0x8, 0x9, 0x1B, 0x1C, 0x1F, 0x20, 0x25, 0x26, 0x29, 0x2A, 0x32, 0x33}) ? B<uint32_t>(0xC420) : 0xFF;
    if (R<uint32_t>(0x1490) <= 21) {
      const int64_t kind = At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), Man()) + 1);
      constexpr uint64_t kKeep = 0xC066198000000;  // motion kinds that keep it
      if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A6E340, int(kind)) && (uint64_t(kind) > 0x33 || ((kKeep >> kind) & 1) == 0))
        R<uint32_t>(0x1490) = 0xFF;
    }
    if (In(B<uint32_t>(0xB5B0), {0x8, 0x9, 0x1B, 0x1C, 0x1F, 0x20, 0x25, 0x26, 0x29, 0x2A, 0x32, 0x33, 0x3F, 0x40})) {
      R<uint32_t>(0x1490) = B<uint32_t>(0xBBAC);
      R<uint32_t>(0x1498) = B<uint32_t>(0xBB98);
    }
  }

  void Finish(uint64_t motion, uint8_t was) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint8_t now = R<uint8_t>(0x45);
    if (was != now) {
      if (now == 0)
        R<uint64_t>(0x3C) = 0;
      else if (now == 2)
        R<uint32_t>(0x3C) = At<uint32_t>(match + kMatchFrame);
      else if (now == 3)
        R<uint32_t>(0x40) = At<uint32_t>(match + kMatchFrame);
    }
    if (B<uint8_t>(0xC698) != 0xFF) {
      R<uint8_t>(0x12A8) = pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A58320, record);
      pes::CallFromPesFrame(s, pes_fn_140A592A0, record, uint32_t(B<uint8_t>(0xC698)));
    }
    pes::CallFromPesFrame(s, pes_fn_140A58F50, record, B<uint32_t>(0xC6B0));

    bool same = false;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14050F560, record) && B<uint32_t>(0xC774) != 0x7E) {
      const int32_t slot = Man() <= 21 ? int32_t(Man() % 11) : 0;
      const uint64_t team = Team(SideOf(int32_t(Man())));
      same = B<uint32_t>(0xC774) == (slot < 11 ? At<uint32_t>(team + kTeamNumbers + 4 * int64_t(slot)) : 0);
    }
    if (same) {
      pes::CallFromPesFrame(s, pes_fn_140A58F40, record, 1);
    } else {
      pes::CallFromPesFrame(s, pes_fn_140A58F40, record, uint32_t(B<uint8_t>(0xC6E5)));
      B<uint32_t>(0xC774) = B<uint8_t>(0xC6E5) != 0 ? B<uint32_t>(0xB5AC) : 0x7E;
    }

    if ((At<uint8_t>(motion + 8) >> 3) & 1) R<uint32_t>(0x14A8) = At<uint32_t>(match + kMatchFrame);
    if (const uint64_t p = B<uint64_t>(0xC700); p != 0) R<uint32_t>(0x1450) = At<uint32_t>(p + 0x40);
    const uint32_t what = B<uint32_t>(0xAD38);
    if (In(what, {0x12, 0x5E, 0x61, 0x62, 0x64}))
      R<uint32_t>(0x1494) = 1;
    else if (In(what, {0x13, 0x14}))
      R<uint32_t>(0x1494) = 2;
    else if (In(what, {0x16, 0x17, 0x1C, 0x63}))
      R<uint32_t>(0x1494) = 0;
    else if (In(what, {0x18, 0x65}))
      R<uint32_t>(0x1494) = 3;
    pes::CallFromPesFrame(s, pes_fn_14092FF60, brain, record);
    pes::CallFromPesFrame(s, pes_fn_14092BD60, brain, record);
  }
};

}  // namespace

void Update(PesState& s, uint64_t brain, uint64_t record) {
  Frame f{s, brain, record};
  const uint64_t motion = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), f.Man());
  pes::CallFromPesFrame(s, pes_fn_140A6CA10, brain + kBrainSensor, At<uint32_t>(brain + 0xB5AC));
  const uint8_t was = At<uint8_t>(record + 0x45);
  f.Copy(motion);
  f.States();
  f.Aim();
  f.Turn(motion);
  f.Ball(motion);
  f.Ways();
  f.Taken();
  f.Last(motion);
  f.Finish(motion, was);
}

}  // namespace pes::man_record
