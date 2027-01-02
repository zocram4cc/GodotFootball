// Between PES's match and match.hpp. 0x1421139A0 is (choice, what asks, detail, flag byte, int*, ?, ?, mind): it gives orders and answers nothing.
#include <cstdint>
#include <new>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "match.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A6E450) X(140A6E220) X(140A6E150) X(140A6E5E0) X(140A6E320) X(141863350) X(14058BCF0) X(140A57800) X(141E532D0) X(141E532E0) \
  X(140A57650) X(1406B3C50) X(140581B70) X(1406B4580) X(14058F220) X(140586A10) X(140A75BE0) X(140A6C6D0) X(14058BD90)             \
  X(14058EB90) X(14058F430) X(14058E680) X(140A76240) X(140477130) X(140585020) X(14044E020) X(140A6CF70) X(14058C870)             \
  X(140587EC0) X(14058F600) X(140588B60) X(140506BA0) X(1405863D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Main;
using namespace pes::touch_choice;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kAskingMan = 0x04, kAskingTeams = 0x38, kAskingObject = 0x40;
constexpr uint64_t kDelays = 0x6A4, kOrderOfMan = 0x5D0, kLists = 0x24840, kListBytes = 88;
constexpr uint64_t kBoxLine = 0x18, kBoxHalfWidth = 0x1C, kHalfLength = 0x00;
constexpr uint64_t kFifth = 0x28, kSixth = 0x30, kEighth = 0x40;  // arguments on the stack
// PES's own room below its caller (seven pushes and 0x300), so that what it asks runs where it does in PES; the locals lie above the
// arguments of the longest call.
constexpr uint64_t kFrame = 0x338, kLocalsAt = 0x80;
static_assert(kLocalsAt + sizeof(Locals) <= kFrame);

class Asked : public Match {
 public:
  uint64_t eighth_ = 0;  // where the eighth argument lies
 public:
  Asked(PesState& s, Locals& l, uint64_t asking, uint64_t detail, uint64_t flag9, uint64_t fifth, uint64_t sixth, uint64_t mind, int side)
      : s_(s), l_(l), asking_(asking), detail_(detail), flag9_(flag9), fifth_(fifth), sixth_(sixth), mind_(mind),
        man_(At<uint32_t>(asking + kAskingMan)), teams_(At<uint64_t>(asking + kAskingTeams)), side_(side) {}

  uint32_t Man() override { return man_; }
  int8_t Action(uint32_t player) override { return pes::touch::DoingOf(s_, player).action; }
  uint16_t Frame(uint32_t player) override { return pes::touch::DoingOf(s_, player).frame; }
  uint16_t ContactFrame(uint32_t player) override { return pes::touch::DoingOf(s_, player).contact_frame; }
  bool IsTimed(int action) override { return Ask<bool>(pes_fn_140A6E450, action); }
  bool ContactNow() override {
    At<uint32_t>(eighth_) &= 0xFF;  // PES stores the answer's byte as four into its caller's eighth argument slot
    return Ask<bool>(pes_fn_140A6E220, AddressOf(pes::touch::DoingOf(s_, man_)));
  }
  bool IsReceiving(int action) override { return Ask<bool>(pes_fn_140A6E150, action) || Ask<bool>(pes_fn_140A6E5E0, action); }
  bool IsKind320(int action) override { return Ask<bool>(pes_fn_140A6E320, action); }
  bool Check863350() override { return Ask<bool>(pes_fn_141863350, asking_); }
  int Delay(uint32_t number) override { return At<int32_t>(pes::touch::TeamOf(s_, side_) + kDelays + 4 * uint64_t(number)); }
  uint32_t MindTick() override { return At<uint32_t>(mind_ + 0x1304); }
  uint32_t Tick() override { return At<uint32_t>(pes::touch::Match() + pes::touch::kMatchTick); }
  int Order() override { return At<int32_t>(Body() + kOrderOfMan); }
  float Facing() override { return pes::touch::MotionOf(s_, man_).facing; }
  pes::touch_choice::Vec3 Where() override { return pes::touch::MotionOf(s_, man_).at; }
  pes::touch_choice::Vec3 MovePerTick() override { return pes::touch::MotionOf(s_, man_).moves; }
  void Velocity() override {
    constexpr float kSlowest_m_s = 0.6944444f;
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    velocity_ = Ask<uint64_t>(pes_fn_140A6C6D0, Body(), Local(l_.velocity), per_tick);
  }
  int KindOfCarrier() override { return Ask<int32_t>(pes_fn_140A75BE0, Body()); }
  void Aim() override { l_.aim = Ask<uint64_t>(pes_fn_140A76240, Body()); }
  pes::touch_choice::Vec3 AimPoint() override { return pes::At<pes::touch_choice::Vec3>(l_.aim); }
  float Measure477130() override { return Ask<float>(pes_fn_140477130, Body()); }
  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }
  int Fps() override { return Ask<int32_t>(pes_fn_141E532E0); }
  uint32_t PassedTo() override { return pes::At<uint32_t>(Analysis() + pes::touch::kAnalysisPassedTo); }
  uint32_t FirstOfOtherList(int other) override { return pes::At<uint32_t>(List(other)); }
  float ListValue(int side) override { return pes::At<float>(List(side) + 4); }
  float SoonestOf() override { return Ask<float>(pes_fn_14044E020, Analysis() + kLists, man_); }
  bool AnalysisFlag(uint32_t at, int side) override { return pes::At<uint8_t>(Analysis() + at + uint64_t(side)) != 0; }
  bool SixthFlag() override { return pes::At<uint8_t>(sixth_) != 0; }
  float BallHeight() override { return pes::At<pes::touch_choice::Vec3>(Ask<uint64_t>(pes_fn_140A57800, BallObject())).y; }
  float BallMeasure() override { return Ask<float>(pes_fn_140A57650, BallObject(), 0); }
  pes::touch_choice::Vec3 BallAhead(int frames) override {
    return pes::At<pes::touch_choice::Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, BallObject(), frames));
  }
  float HalfLength() override { return pes::At<float>(Field() + kHalfLength); }
  float BoxLine() override { return pes::At<float>(Field() + kBoxLine); }
  float BoxHalfWidth() override { return pes::At<float>(Field() + kBoxHalfWidth); }
  bool Flag9() override { return pes::At<uint8_t>(flag9_) != 0; }

  bool Rule6B4580() override {
    Ask<void>(pes_fn_1406B3C50, Local(l_.work_a));
    Ask<void>(pes_fn_140581B70, Local(l_.work_b));
    return Ask<bool>(pes_fn_1406B4580, pes::At<uint64_t>(asking_ + kAskingObject), 69, BallObject(), Local(l_.work_b), Local(l_.work_a));
  }
  int Argument5() override { return pes::At<int32_t>(fifth_); }
  void Rule58BCF0Kicking() override {
    Ask<void>(pes_fn_14058BCF0, Local(l_.order), Local(l_.delay), mind_, fifth_, sixth_, Local(l_.a), Local(l_.b), asking_, detail_, uint8_t{0});
  }
  bool Rule58BCF0Answers(bool was_71) override {
    return Ask<bool>(pes_fn_14058BCF0, Local(l_.frames), Local(l_.v68), mind_, fifth_, sixth_, Local(l_.a), Local(l_.b), asking_, detail_,
                     uint8_t(was_71));
  }
  bool Rule58F220(uint8_t frames) override { return Ask<bool>(pes_fn_14058F220, teams_, man_, frames); }
  int Rule586A10() override { return Ask<int32_t>(pes_fn_140586A10, teams_, man_, l_.v68, mind_, Local(l_.waited_58)); }
  bool Rule58BD90(float facing) override {
    return Ask<bool>(pes_fn_14058BD90, Local(l_.frames), Local(l_.v68), Local(l_.v50), Local(l_.ahead), velocity_, facing, Local(l_.kind_80),
                     fifth_, Local(l_.a), Local(l_.b78), Local(l_.b), asking_, detail_);
  }
  bool Rule58EB90() override { return Ask<bool>(pes_fn_14058EB90, Local(l_.frames), mind_, asking_, sixth_); }
  bool Rule58E680() override {
    return Ask<bool>(pes_fn_14058E680, Local(l_.frames), mind_, fifth_, sixth_, asking_, detail_, Local(l_.b));
  }
  bool Rule58F430(uint8_t frames) override { return Ask<bool>(pes_fn_14058F430, teams_, man_, frames); }
  bool Rule585020(uint8_t Locals::*out) override { return Ask<bool>(pes_fn_140585020, asking_, mind_, fifth_, Local(l_.*out)); }
  bool Rule58C870(bool was_71) override {
    return Ask<bool>(pes_fn_14058C870, Local(l_.frames), Local(l_.b76), Local(l_.b), mind_, fifth_, sixth_, asking_, detail_,
                     uint8_t(was_71));
  }
  bool Rule587EC0() override { return Ask<bool>(pes_fn_140587EC0, Local(l_.frames), mind_, asking_); }
  bool Rule58F600() override { return Ask<bool>(pes_fn_14058F600, asking_, detail_, mind_); }
  bool Rule588B60(uint8_t b) override {
    return Ask<bool>(pes_fn_140588B60, Local(l_.frames), mind_, asking_, Local(l_.point), Local(l_.b77), Local(l_.b76), Local(l_.b74), b);
  }
  bool Rule506BA0(uint8_t which, uint8_t frames) override { return Ask<bool>(pes_fn_140506BA0, asking_, which, frames); }
  bool Rule5863D0() override { return Ask<bool>(pes_fn_1405863D0, asking_, fifth_); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Local(const auto& v) { return AddressOf(v); }  // the locals are on the PES stack
  uint64_t Body() { return AddressOf(pes::touch::MotionOf(s_, man_)); }
  uint64_t Analysis() const { return pes::At<uint64_t>(teams_ + pes::touch::kTeamsAnalysis); }
  uint64_t List(int side) const { return Analysis() + kLists + (uint32_t(side) < 2 ? uint64_t(side) * kListBytes : 0); }
  static uint64_t BallObject() { return pes::At<uint64_t>(Main() + pes::touch::kMainBall); }
  static uint64_t Field() { return pes::At<uint64_t>(Main() + pes::touch::kMainField); }

  PesState& s_;
  Locals& l_;
  const uint64_t asking_, detail_, flag9_, fifth_, sixth_, mind_;
  const uint32_t man_;
  const uint64_t teams_;
  const int side_;
  uint64_t velocity_ = 0;
};

void Run(PesState& s) {
  const uint64_t choice = s.gpr[RCX], asking = s.gpr[RDX], detail = s.gpr[R8], flag9 = s.gpr[R9], entry = s.gpr[RSP];
  const uint64_t fifth = pes::At<uint64_t>(entry + kFifth), sixth = pes::At<uint64_t>(entry + kSixth),
                 mind = pes::At<uint64_t>(entry + kEighth);
  const uint32_t man = pes::At<uint32_t>(asking + kAskingMan);
  const int side = man >= kTeamSize && man < kPlayers;
  s.gpr[RSP] = entry - kFrame;  // 16-aligned, as PES's is; Locals wants that
  Locals& locals = *new (reinterpret_cast<void*>(s.gpr[RSP] + kLocalsAt)) Locals{};
  Asked match(s, locals, asking, detail, flag9, fifth, sixth, mind, side);
  match.eighth_ = entry + kEighth;
  ChooseTouch(match, pes::At<Choice>(choice), pes::At<Detail>(detail), pes::At<Mind>(mind), locals, side);
  pes::At<uint8_t>(entry + kEighth) = locals.b;  // PES's own byte lies in that slot
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(1421139A0, Run, {s.gpr[RCX], sizeof(Choice)}, {s.gpr[R8], sizeof(Detail)},
                   {pes::At<uint64_t>(s.gpr[RSP] + kEighth), sizeof(Mind)}, {s.gpr[RSP] + kEighth, 4})
