// Between PES's match and free.hpp. 0x14066F200: (teams, man, place) -> whether free.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "free.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1405969B0) X(140A48A10) X(140A401C0) X(1405A4790) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::place_free::RunPart;
using pes::place_free::Vec3;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xB8;  // seven registers and 0x80 bytes
constexpr uint64_t kMainMatch = 0x270, kOnPitch = 0x1748, kKeptSet = 0xB8E8, kKeptMan = 0xB8D4, kRunRecords = 0xA2CC, kRunRecordBytes = 0x34,
                   kBody = 0x55C;

class Match final : public pes::place_free::Match {
 public:
  Match(PesState& s, uint64_t teams, uint64_t orders, uint64_t on_pitch) : s_(s), teams_(teams), orders_(orders), on_pitch_(on_pitch) {}
  bool OnPitch(uint32_t man) override { return man <= 21 && At<uint8_t>(on_pitch_ + man) != 0; }
  bool MayGo(int k) override {
    const uint32_t who = At<uint32_t>(Record(k, 1));
    return CallFromPesFrame<bool>(s_, pes_fn_1405A4790, teams_, who, 0, uint8_t{1}, uint8_t{0});
  }
  RunPart Part(int k) override {
    const uint64_t part = Record(k, 0);
    return {At<int32_t>(part + 4), At<int32_t>(part + 8)};
  }
  uint32_t TicksPerSecond() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  Vec3 Position(uint32_t man) override { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBody); }

 private:
  uint64_t Record(int k, int part) {
    return CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0, orders_ + kRunRecords + kRunRecordBytes * k, part);
  }
  PesState& s_;
  const uint64_t teams_, orders_, on_pitch_;
};

void IsFree(PesState& s) {
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  s.gpr[RSP] -= kBelow;
  const uint64_t on_pitch = At<uint64_t>(Main() + kMainMatch) + kOnPitch;
  const uint64_t orders = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const int32_t named = CallFromPesFrame<int32_t>(s, pes_fn_1405969B0, teams, side);
  const int32_t kept = At<uint8_t>(orders + kKeptSet) != 0 ? At<int32_t>(orders + kKeptMan) : 255;
  const Vec3 mine = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kBody);
  Match match(s, teams, orders, on_pitch);
  const bool free = pes::place_free::IsFree(match, man, side, named, kept, mine, At<const Vec3>(place));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = free;
}

}  // namespace

PES_REPLACE_ANSWERS(14066F200, IsFree, 1)
