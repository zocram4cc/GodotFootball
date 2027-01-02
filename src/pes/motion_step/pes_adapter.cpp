// 0x142106110 against PES's match: one step of a man's played motion. Only this file knows PES's calling convention and addresses.
#include <cstring>

#include "../ball_flight/pes_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

// PES's functions this calls.
#define PES_FUNCTIONS(X)                                                                                                                    \
  X(140A48A10) X(140A48910) X(140A6E3F0) X(140A76240) X(140A76270) X(140A76410) X(140A6E1C0) X(140A6E0F0) X(140A760B0) X(140A6E6B0)        \
  X(140A76210) X(140A6E1E0) X(140414640) X(140A74160) X(140A6E130) X(1421066D0) X(140A76440) X(140A75B50) X(140A760C0) X(140A76370) X(140A76300) X(1409F7FF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::shape;
using pes::At;
using pes::CallFromPesFrame;
using pes::ball_flight::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// What the motion is told, as PES lays it out.
struct Told {
  uint64_t move, body;
  uint32_t man;
  Vec3 target, stands;
  uint8_t class_, held_back, plain_sheet, state_byte, zero;
  uint8_t unset[3];
  float body_number;
  uint8_t on_the_ball;
};
static_assert(offsetof(Told, class_) == 0x2C && offsetof(Told, body_number) == 0x34 && offsetof(Told, on_the_ball) == 0x38);

// (-, the asker: +4 his number, the state of the motion, the motion)
void Step(PesState& s) {
  const uint64_t self = s.gpr[RDX], state = s.gpr[R8], motion = s.gpr[R9];
  constexpr uint64_t kKind = 0x874, kId = 0x878, kClass = 0x8D0, kOwnTarget = 0x894, kOther = 0x8DC, kHeld = 0xE30, kLimit = 0xE3C;
  constexpr uint64_t kResult = 0x195C, kByte = 0x195D, kAim = 0x1968;
  constexpr uint64_t kMainMatch = 0x270, kMainSheets = 0x180, kSheets = 24, kSheetBytes = 116, kSheetMan = 0x20, kSheetByte = 0xD;
  constexpr uint64_t kBodyPosition = 0x55C, kBodyNumber = 0x5CC, kBodyState = 0x5D0, kMatchByte = 0x11B0, kOfMotion = 0x2D4, kKnowsHolder = 0x2601C;
  const uint64_t entry = s.gpr[RSP], base = entry - 0x108;
  const uint64_t stands_at = base + 0x20, moved_at = entry - 0x78, aim_at = entry - 0x88, told_at = entry - 0xD8;
  At<uint64_t>(entry + 0x10) = self;  // PES's own slot for the argument
  s.gpr[RSP] = base;

  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), At<uint32_t>(self + 4));
  const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(self + 4));
  At<Vec3>(stands_at) = At<Vec3>(body + kBodyPosition);
  uint8_t held_back = 0, plain = 0;
  const uint32_t man = At<uint32_t>(self + 4);
  const uint64_t sheets = At<uint64_t>(Main() + kMainSheets);
  if (man <= 21)
    for (uint64_t k = 0; k < kSheets; ++k)
      if (At<uint32_t>(sheets + k * kSheetBytes + kSheetMan) == man) {
        plain = At<uint8_t>(sheets + k * kSheetBytes + kSheetByte) == 0;
        break;
      }

  const auto yes = [&](void (*f)(PesState&), uint64_t of) { return CallFromPesFrame<bool>(s, f, of); };
  const auto where = [&](uint64_t of) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, of); };
  const auto move_byte = [&](int k) { return uint64_t(int64_t(At<int8_t>(move + k))); };

  const int kind = At<int32_t>(state + kKind);
  if (!yes(pes_fn_140A6E3F0, move_byte(1)) && yes(pes_fn_140A6E3F0, move_byte(3))) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    At<Vec3>(moved_at) = At<Vec3>(where(motion));
    CallFromPesFrame<void>(s, pes_fn_140A76270, motion);
    if (At<uint8_t>(match + kMatchByte) == 22 && kind != 3 && At<int32_t>(body + kBodyState) != 4)
      CallFromPesFrame<void>(s, pes_fn_140A76410, motion, moved_at);
  }

  const uint32_t id = At<uint32_t>(state + kId);
  uint32_t class_ = 3;
  float limit = 16.0f;
  uint8_t plain_sheet = plain;
  if (id != 0) {
    held_back = At<uint8_t>(state + kHeld) == 0;
    const bool aimed = yes(pes_fn_140A6E3F0, id) || yes(pes_fn_140A6E1C0, id) || yes(pes_fn_140A6E0F0, id) || id == 72 || id == 92;
    if (aimed) {
      const uint64_t other = state + kOther;
      const auto follow_the_other = [&] {
        if (At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A760B0, other) + kOfMotion) == 0) return false;
        if (!yes(pes_fn_140A6E6B0, other)) return false;
        if (!yes(pes_fn_140A6E6B0, body)) {
          const float most = uint32_t(kind) <= 1 || kind == 63 ? 1.0f : 0.09000000357627869f;
          const uint64_t at = where(other);
          const float x = At<float>(body + kBodyPosition) - At<float>(at), z = At<float>(body + kBodyPosition + 8) - At<float>(at + 8);
          if (most > z * z + x * x) return false;
        }
        const auto same = [](uint64_t a, uint64_t b) {
          const Vec3 &u = At<Vec3>(a), &v = At<Vec3>(b);
          return v.x == u.x && v.y == u.y && v.z == u.z;
        };
        bool already = false;
        if (yes(pes_fn_140A6E6B0, motion)) {
          const uint64_t of_other = CallFromPesFrame<uint64_t>(s, pes_fn_140A76210, other, 0);
          const uint64_t own = CallFromPesFrame<uint64_t>(s, pes_fn_140A76210, motion, 0);
          if (same(of_other, own)) {
            const uint64_t at_other = where(other);
            const uint64_t at_own = where(motion);
            already = same(at_other, at_own) && yes(pes_fn_140A6E1E0, move_byte(1));
          }
        }
        if (!already) CallFromPesFrame<void>(s, pes_fn_140414640, motion, other);
        At<Vec3>(stands_at) = At<Vec3>(where(motion));
        return true;
      };
      if (!follow_the_other()) {
        if (uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A74160, motion)) > 2 && !yes(pes_fn_140A6E130, id))
          CallFromPesFrame<void>(s, pes_fn_140A76270, motion);
        At<Vec3>(stands_at) = At<Vec3>(state + kOwnTarget);
      }
    }
    if (aimed || id == 7) {
      class_ = At<uint32_t>(state + kClass);
      limit = At<float>(state + kLimit);
    }
    if (plain != 0 && !(uint32_t(kind - 2) <= 1 || kind == 108)) plain_sheet = 0;
  }

  const uint8_t kept = At<uint8_t>(state + kByte) == 0 ? plain_sheet : 0;
  CallFromPesFrame<void>(s, pes_fn_1421066D0, aim_at, self);
  Told& told = At<Told>(told_at);
  told.move = move;
  told.body = body;
  told.man = At<uint32_t>(self + 4);
  const uint64_t knows = At<uint64_t>(At<uint64_t>(self + 0x38) + 0x18);
  told.target = At<Vec3>(aim_at);
  told.class_ = uint8_t(class_);
  told.held_back = held_back;
  told.plain_sheet = kept;
  told.state_byte = At<uint8_t>(state + kByte);
  told.zero = 0;
  told.stands = At<Vec3>(stands_at);
  told.body_number = At<float>(body + kBodyNumber);
  told.on_the_ball = 0;
  const uint32_t holder = At<uint32_t>(knows + kKnowsHolder);
  if (holder <= 21) told.on_the_ball = told.man == holder;
  if (kind == 2) limit = limit <= 16.0f ? limit * 1.125f : (limit - 16.0f) * 1.25f + 16.0f;

  const uint8_t result = uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A76440, motion, told_at));
  if (limit <= 0 && !(limit == 0 && (kind == 1 || kind == 17 || kind == 102))) limit = CallFromPesFrame<float>(s, pes_fn_140A75B50, motion);
  if (yes(pes_fn_140A6E6B0, motion) && At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A760B0, motion) + kOfMotion) != 0) {
    const uint8_t of = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A760B0, motion) + kOfMotion);
    if (of > uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_140A760C0, motion)) && id != 0) {
      CallFromPesFrame<void>(s, pes_fn_140A76370, motion, limit);
      CallFromPesFrame<void>(s, pes_fn_140A76300, motion, id);
    }
  }
  At<Vec3>(state + kAim) = At<Vec3>(aim_at);
  At<uint8_t>(state + kResult) = result;
  s.gpr[RSP] = entry;
}

// (the order, -, the motion's state): copies the order into the state
void TakeOver(PesState& s) {
  const uint64_t order = s.gpr[RCX], second = s.gpr[RDX], state = s.gpr[R8];
  constexpr uint64_t kWhat = 4, kBlock = 0x10, kBlockBytes = 0x874, kOwnBlock = 0x10E8;
  At<uint8_t>(state + 0x195F) = At<uint8_t>(order + kWhat);
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - 0x28;
  At<uint8_t>(state + 0x195D) = uint8_t(CallFromPesFrame<uint64_t>(s, pes_fn_1409F7FF0, order, second, state));
  s.gpr[RSP] = entry;
  At<uint8_t>(state + 0x19B8) = At<int32_t>(order + kWhat) == 3;
  std::memcpy(reinterpret_cast<void*>(state + kOwnBlock), reinterpret_cast<const void*>(order + kBlock), kBlockBytes);
  At<uint8_t>(state + 0x197D) = At<uint8_t>(order);
  At<uint8_t>(state + 0x197E) = At<uint8_t>(order + 1);
}

}  // namespace

PES_REPLACE(142106110, Step, {s.gpr[R8] + 0x1968, 12}, {s.gpr[R8] + 0x195C, 1})
PES_REPLACE(1409322D0, TakeOver, {s.gpr[R8] + 0x10E8, 0x874}, {s.gpr[R8] + 0x195D, 1}, {s.gpr[R8] + 0x195F, 1}, {s.gpr[R8] + 0x197D, 2},
            {s.gpr[R8] + 0x19B8, 1})
