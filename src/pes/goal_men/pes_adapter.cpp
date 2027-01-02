// Between PES's match and list.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "list.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140474C40) X(140A8F890) X(140A638C0) X(141E53540)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::goal_men::GoalMen;
using pes::goal_men::Man;
using pes::goal_men::Vec3;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchOnPitch = 0x1748, kMatchLeftOut = 0x175E, kTeamForward = 0x254, kMotionPosition = 0x55C;
constexpr uint64_t kCompare = 0x1421399A0;
constexpr uint64_t kFrame = 0xC8, kScratch = 0xD0;

class PesMatch final : public pes::goal_men::Match {
 public:
  // PES reads the field and the match before it asks for the side's team.
  PesMatch(PesState& s, uint64_t asked, int32_t side)
      : s_(s), asked_(asked), field_(At<uint64_t>(Main() + pes::carrier::kMainField)), match_(At<uint64_t>(Main() + pes::carrier::kMainMatch)),
        team_(Ask<uint64_t>(pes_fn_140A48A30, Main(), side)) {}

  float HalfLength() override { return At<float>(field_); }
  float GoalHalfWidth() override { return At<float>(field_ + 8); }
  int8_t Forward() override { return At<int8_t>(team_ + kTeamForward); }
  const Vec3* Place(uint32_t man) override { return &At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), man) + kMotionPosition); }
  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0); }
  bool LeftOut175E(uint32_t man) override { return At<uint8_t>(match_ + kMatchLeftOut + man) != 0; }
  float Squared(const Vec3& a, const Vec3& b) override {
    return Ask<float>(pes_fn_140A8F890, reinterpret_cast<uint64_t>(&a), reinterpret_cast<uint64_t>(&b));
  }
  float Angle(const Vec3& from, const Vec3& to) override {
    return At<float>(Ask<uint64_t>(pes_fn_140474C40, reinterpret_cast<uint64_t>(&from), s_.gpr[RSP] + kScratch, reinterpret_cast<uint64_t>(&to)));
  }
  uint8_t Value638C0(uint32_t man) override { return Ask<uint8_t>(pes_fn_140A638C0, asked_, man); }
  void SortByDistance(Man* men, uint32_t count) override {
    Ask<void>(pes_fn_141E53540, reinterpret_cast<uint64_t>(men), count, 32, kCompare);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }

  PesState& s_;
  uint64_t asked_, field_, match_, team_;
};

// (list, teams, side)
void ListGoalMen(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX];
  const int32_t side = int32_t(s.gpr[R8]);
  s.wr(out + 0x2C, 0, 4);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams, side);
  pes::goal_men::ListGoalMen(match, uint32_t(side), At<GoalMen>(out));
  s.gpr[RSP] += kFrame;
}

}  // namespace

PES_REPLACE(142138CF0, ListGoalMen, {s.gpr[RCX], sizeof(GoalMen)})
