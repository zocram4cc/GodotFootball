// Between PES's match and grade.hpp: 0x1409F8870 (the command's object, the caller's object, two flags, the given grade) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "grade.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E190) X(140A3E880) X(140A489F0) X(140A48A10) X(140A57710) X(140A62EA0) X(140A65B80) X(140A84F20)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::command_grade;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x78, kBall = 0x20, kFirstOut = 0x30;  // PES's stack below its caller's, and its two locals
constexpr uint64_t kSelfMan = 0x04, kSelfCommand = 0x28, kSelfTeams = 0x38, kCallerSet = 0x5C3, kActionKind = 0x14;

class Man {
 public:
  Man(PesState& s, uint64_t self, uint64_t caller, uint64_t frame) : s_(s), self_(self), caller_(caller), frame_(frame) {}

  void LookHimUp() {
    events_ = At<uint64_t>(At<uint64_t>(self_ + kSelfTeams) + kTeamsBallEvents);
    action_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), Number());
    Ask(pes_fn_140A48A10, Main(), Number());  // answer unused
    At<uint64_t>(frame_ + kBall) = At<uint64_t>(Main() + kMainBall);
    event_ = Ask<uint64_t>(pes_fn_140A3E190, events_, 0);
  }
  bool HasACommand() const { return At<uint64_t>(self_ + kSelfCommand) != 0; }
  bool IsCallerSet() const { return At<uint8_t>(caller_ + kCallerSet) != 0; }
  bool HasHisOwnEvent() {
    const uint64_t p = Ask<uint64_t>(pes_fn_140A84F20, Number());
    return At<uint8_t>(p) && At<int32_t>(p + 4) == kNumbers.own_event_kind && At<uint8_t>(p + 0x3C);
  }
  bool IsTheEventHis() {
    const uint32_t man = Ask<uint32_t>(pes_fn_140A62EA0, At<uint64_t>(self_ + kSelfTeams), At<uint64_t>(event_ + 4));
    return man == Number() && At<uint32_t>(event_) - kNumbers.event_first <= kNumbers.event_second - kNumbers.event_first;
  }
  bool DidHisSidePlayLast() {
    const uint32_t side = int32_t(Number()) >= kTeamSize && int32_t(Number()) < kPlayers;
    return At<uint32_t>(Ask<uint64_t>(pes_fn_140A3E880, events_)) == side;
  }
  bool HasNoAction() const { return At<int32_t>(action_ + kActionKind) == 0; }
  uint8_t CommandByte() const { return At<uint8_t>(Command()); }
  int Sort() { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A65B80, Command(), frame_ + kFirstOut) + 8); }
  void AskTheBall() { Ask(pes_fn_140A57710, At<uint64_t>(frame_ + kBall)); }  // answer unused
  // PES puts this one where it kept the ball.
  uint8_t CommandsGrade() { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A65B80, Command(), frame_ + kBall) + 8); }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint32_t Number() const { return At<uint32_t>(self_ + kSelfMan); }
  uint64_t Command() const { return At<uint64_t>(self_ + kSelfCommand); }

  PesState& s_;
  const uint64_t self_, caller_, frame_;
  uint64_t events_ = 0, action_ = 0, event_ = 0;
};

void CommandGradeReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  Man he(s, s.gpr[RCX], s.gpr[RDX], frame);
  const bool first_flag = uint8_t(s.gpr[R8]) != 0, event_must_be_his = uint8_t(s.gpr[R9]) != 0;
  const uint8_t given = At<uint8_t>(entry + 0x28);
  s.gpr[RSP] = frame;
  const uint8_t grade = Grade(he, given, first_flag, event_must_be_his);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = grade;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F8870, CommandGradeReplaced, 1)
