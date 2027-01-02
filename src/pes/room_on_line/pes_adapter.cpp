// Between PES's match and room.hpp. 0x142118700: (record, teams, first man, -, opponent, ball object, target, frames, flag out, keep width).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "room.hpp"

#define PES_FUNCTIONS(X)                                                                                                                   \
  X(140A489F0) X(140A48A10) X(140A8F860) X(140474C40) X(140A8F7C0) X(140470D60) X(140A53DF0) X(140A91120) X(1404583B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::room_on_line::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x108;  // five registers and 0xE0 bytes
constexpr uint64_t kAheadAt = 0x40, kKeptAt = 0x50, kAlongAt = 0x60, kNearAt = 0x70;
constexpr uint64_t kHeading = 0xE0, kReach = 0xEC, kExtra = 0xF0, kRoom = 0xF4, kBallPoint = 0x40, kBody = 0x55C, kVelocity = 0x574,
                   kAction = 0x5D0;

class Match final : public pes::room_on_line::Match {
 public:
  // `entry`: PES's stack at its start; it keeps its angles in two of its caller's argument slots, which it has read by then.
  Match(PesState& s, uint64_t record, uint64_t teams, uint64_t entry)
      : s_(s), record_(record), teams_(teams), turned_(entry + 0x30), angle_(entry + 0x40) {}
  float Apart(const Vec3& a, const Vec3& b) override {
    return CallFromPesFrame<float>(s_, pes_fn_140A8F860, AddressOf(a), AddressOf(b));
  }
  float Bearing(const Vec3& from, const Vec3& to) override {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(from), angle_, AddressOf(to)));
  }
  void Move(Vec3& point, float angle, float metres) override {
    At<float>(angle_) = angle;
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), angle_, metres);
  }
  void MoveAlongRecord(Vec3& point, float metres) override {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), record_ + kHeading, metres);
  }
  void MoveBack(Vec3& point, float metres) override {
    const uint64_t turned = CallFromPesFrame<uint64_t>(s_, pes_fn_140470D60, record_ + kHeading, turned_, 180.0f);
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), turned, metres);
  }
  bool InLane(const Vec3& from, const Vec3& to, float heading, float width, float length, float back) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A53DF0, teams_, AddressOf(from), AddressOf(to), heading, width, length, back);
  }
  bool Foot(float& t, const Vec3& from, const Vec3& to, const Vec3& of) override {
    At<float>(angle_) = t;
    const bool found = CallFromPesFrame<bool>(s_, pes_fn_140A91120, angle_, AddressOf(from), AddressOf(to), AddressOf(of));
    t = At<float>(angle_);
    return found;
  }
  float OffRecordHeading(float angle) override {
    At<float>(angle_) = angle;
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, record_ + kHeading, angle_);
  }

 private:
  PesState& s_;
  const uint64_t record_, teams_, turned_, angle_;
};

void Narrow(PesState& s) {
  const uint64_t record = s.gpr[RCX], teams = s.gpr[RDX];
  const uint32_t first = At<uint32_t>(s.gpr[R8]);
  const uint32_t man = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  const uint64_t ball = s.rd(s.gpr[RSP] + 0x30, 8), target = s.rd(s.gpr[RSP] + 0x38, 8);
  const uint32_t frames = uint32_t(s.rd(s.gpr[RSP] + 0x40, 4));
  const uint64_t flag = s.rd(s.gpr[RSP] + 0x48, 8);
  const bool keep_width = uint8_t(s.rd(s.gpr[RSP] + 0x50, 1)) != 0;
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_140A489F0, Main(), first);  // asked, not used
  const uint64_t other = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), first);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  CallFromPesFrame(s, pes_fn_140A489F0, Main(), man);  // asked, not used
  const pes::room_on_line::Opponent him = {At<Vec3>(body + kBody), At<Vec3>(body + kVelocity), At<uint32_t>(body + kAction)};
  const pes::room_on_line::Case c = {At<const Vec3>(ball + kBallPoint), At<const Vec3>(target), At<const Vec3>(other + kBody), frames,
                                     keep_width};
  pes::room_on_line::Places places = {At<Vec3>(s.gpr[RSP] + kAheadAt), At<Vec3>(s.gpr[RSP] + kKeptAt),
                                      At<Vec3>(s.gpr[RSP] + kAlongAt), At<Vec3>(s.gpr[RSP] + kNearAt)};
  pes::room_on_line::Record of = {At<float>(record + kHeading), At<float>(record + kReach), At<float>(record + kExtra),
                                  At<float>(record + kRoom)};
  At<uint8_t>(flag) = 0;
  Match match(s, record, teams, entry);
  pes::room_on_line::Narrow(match, c, him, of, places);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(142118700, Narrow, {s.gpr[RCX] + kRoom, 4}, {s.rd(s.gpr[RSP] + 0x48, 8), 1}, {s.gpr[RSP] + 0x30, 4, true},
            {s.gpr[RSP] + 0x40, 4, true})
