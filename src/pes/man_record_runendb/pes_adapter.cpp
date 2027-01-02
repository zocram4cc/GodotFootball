// Between PES's match and record.hpp. 0x14063C9F0 is (the record, the asker's own, man); nothing is written for a number past the 22.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "record.hpp"

#define PES_FUNCTIONS(X)                                                                                                          \
  X(140A489D0) X(140A3AE30) X(140A6E150) X(1405AEF10) X(140470D60) X(14063A420) X(140A40BD0) X(14124DAD0) X(140A3AF30)       \
  X(141B59E20) X(1408C75C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::man_record::Record;
using pes::man_record::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kMainPads = 0x180, kPadBytes = 116, kPadMan = 0x20, kPadFlag = 0x0D, kPads = 24;
constexpr uint64_t kPositions = 0x4BD4, kDoingStick = 0x124;
// PES's own room below its caller, and where 0x140470D60 and 0x140A40BD0 answer into (its caller's slot for the third argument).
constexpr uint64_t kFrame = 0x98, kOutAt = 0xB0;

class Asked : public pes::man_record::Match {
 public:
  Asked(PesState& s, uint64_t record, uint64_t asker) : s_(s), record_(record), asker_(asker) {}

  void Gather(uint32_t man) override {
    side_ = int32_t(man) >= int32_t(pes::man_record::kTeamSize);  // signed, as PES: a man below nought is of the first side
    pads_ = At<uint64_t>(Main() + kMainPads);
    side_record_ = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    info_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), man);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), man);
    doing_ = Ask<uint64_t>(pes_fn_140A48910, Main(), man);
  }
  int32_t FromSideRecord(uint32_t number) override { return Ask<int32_t>(pes_fn_140A3AE30, side_record_, number); }
  float AttackHeading() override { return At<float>(team_ + pes::touch::kTeamHeading); }
  int8_t Forward() override { return At<int8_t>(team_ + pes::touch::kTeamForward); }
  Vec3 Where() override { return pes::At<pes::touch::Motion>(motion_).at; }
  float Facing() override { return pes::At<pes::touch::Motion>(motion_).facing; }
  bool IsReceiving() override { return Ask<bool>(pes_fn_140A6E150, pes::At<pes::touch::Doing>(doing_).action); }
  float TurnOfMotion(float) override {
    const uint64_t facing = record_ + offsetof(Record, facing);
    const float half = Ask<float>(pes_fn_1405AEF10, facing, doing_ + kDoingStick) * pes::man_record::kStickShare;
    return pes::At<float>(Ask<uint64_t>(pes_fn_140470D60, facing, Slot(kOutAt), half));
  }
  int32_t Position(uint32_t number) override { return pes::At<int32_t>(team_ + kPositions + 4 * uint64_t(number)); }
  void FromAsker(uint8_t*) override { Ask<void>(pes_fn_14063A420, record_ + offsetof(Record, from_asker), asker_, side_); }
  uint32_t FromTeam() override { return pes::At<uint32_t>(Ask<uint64_t>(pes_fn_140A40BD0, team_, Slot(kOutAt))); }
  uint32_t FromInfo() override { return pes::At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, info_) + 0x34); }
  uint32_t OfThree(int32_t from_side_record, uint32_t index, bool first) override {
    if (first) three_ = Ask<uint64_t>(pes_fn_140A3AF30, side_record_, from_side_record);
    return Ask<uint32_t>(pes_fn_1408C75C0, Ask<uint64_t>(pes_fn_141B59E20, three_), index);
  }
  uint8_t PadFlag(uint32_t man) override {
    for (uint64_t i = 0; i < kPads; ++i) {
      const uint64_t pad = pads_ + i * kPadBytes;
      if (pes::At<uint32_t>(pad + kPadMan) == man) return pes::At<uint8_t>(pad + kPadFlag) != 0;
    }
    return 0;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }

  PesState& s_;
  const uint64_t record_, asker_;
  int side_ = 0;
  uint64_t pads_ = 0, side_record_ = 0, team_ = 0, info_ = 0, motion_ = 0, doing_ = 0, three_ = 0;
};

void Run(PesState& s) {
  const uint64_t record = s.gpr[RCX], asker = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R8]);
  if (man >= pes::man_record::kPlayers) return;
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, record, asker);
  pes::man_record::Fill(match, pes::At<Record>(record), man);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14063C9F0, Run, {s.gpr[RCX], sizeof(Record)})
