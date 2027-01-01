// Between PES's match and first_way.hpp: 0x14212C2C0 (unused, room for the answer, what he knows) answers a byte.
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "first_way.hpp"

#define PES_FUNCTIONS(X) \
  X(1404583B0) X(14046F230) X(140470D60) X(1404AB8E0) X(14063DE20) X(14063E960) X(140A3E190) X(140A48A10) X(140A4E250) X(140A57450) X(140A57800) X(140A60300) X(140A60320) X(140A62FE0) X(141E532E0) X(142119D80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::feint_first_way;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x1B8;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kOut = 0x60, kSpeed = 0x68, kPosition = 0x80, kLastEvent = 0xA0, kEventBefore = 0x110, kEventBytes = 0x64;
constexpr uint64_t kSensesComing = 0x6C, kPlanAngle = 0xC0, kMotionHeading = 0x554;

class Man {
 public:
  explicit Man(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - kFrame), answer_at_(s.gpr[RDX]), t_(At<Thought>(s.gpr[R8])),
        answer_(At<pes::carrier::Answer>(answer_at_)) {
    s_.gpr[RSP] = frame_;
  }
  ~Man() { s_.gpr[RSP] = entry_; }

  void LookHimUp() {
    man_ = uint32_t(t_.he->player);
    events_ = At<uint64_t>(t_.teams + kTeamsBallEvents);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), man_);
    ball_ = At<uint64_t>(Main() + kMainBall);
  }
  bool HasTheSkill() { return Ask<bool>(pes_fn_14063E960, t_.teams, man_, kNumbers.skill); }
  bool IsTheBallComing() const { return At<uint8_t>(AddressOf(*t_.senses) + kSensesComing) != 0; }

  void LookAtTheBallsWay() { Ask(pes_fn_140A57450, ball_, frame_ + kSpeed, 0); }
  float SpeedX() const { return At<float>(frame_ + kSpeed); }
  float SpeedY() const { return At<float>(frame_ + kSpeed + 4); }
  float SpeedZ() const { return At<float>(frame_ + kSpeed + 8); }
  float BallHeight() { return At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_) + 4); }
  bool WereTheLastTwoEventsHis() {
    CopyEvent(0, frame_ + kLastEvent);
    CopyEvent(1, frame_ + kEventBefore);
    At<uint64_t>(frame_ + kOut) = Ask<uint64_t>(pes_fn_140A62FE0, t_.teams, uint32_t(t_.he->player));
    return Ask<bool>(pes_fn_140A60300, frame_ + kLastEvent + 4, frame_ + kOut) &&
           Ask<bool>(pes_fn_140A60320, frame_ + kEventBefore + 4, frame_ + kOut);
  }
  void AnswerThePlansWay(int kind) {
    answer_.act = kNumbers.act;
    Do(pes_fn_142119D80, answer_at_ + 8);
    answer_.how = At<int32_t>(Plan());
    answer_.receiver = kind;
    answer_.one_two = 1;
  }

  float BodyOffHisMotion() {
    const uint64_t way = Ask<uint64_t>(pes_fn_1404AB8E0, motion_, frame_ + kOut);
    return Ask<float>(pes_fn_1404583B0, motion_ + kMotionHeading, way);
  }
  float BallsWayOffThePlan() {
    const uint64_t plan = Plan();
    const uint64_t speed = Ask<uint64_t>(pes_fn_140A57450, ball_, frame_ + kPosition, 0);
    const uint64_t angle = Ask<uint64_t>(pes_fn_14046F230, speed, frame_ + kOut);
    return Ask<float>(pes_fn_1404583B0, angle, plan);
  }
  float BodyOffThePlan() { return Ask<float>(pes_fn_1404583B0, motion_ + kMotionHeading, Plan()); }
  // 0x14063DE20 (OPEN): something along the plan's way within a quarter second.
  bool IsTheWayTaken() {
    const uint64_t plan = Plan();
    At<uint64_t>(frame_ + kSpeed) = frame_ + kOut;
    At<uint32_t>(frame_ + kOut) = At<uint32_t>(plan);
    for (int axis = 0; axis < 3; ++axis)
      At<uint32_t>(frame_ + kPosition + axis * 4) = At<uint32_t>(motion_ + kMotionPosition + axis * 4);
    const uint32_t man = uint32_t(t_.he->player);
    const uint32_t quarter = Ask<uint32_t>(pes_fn_141E532E0) >> 2;
    return Ask<bool>(pes_fn_14063DE20, t_.teams, man, frame_ + kPosition, frame_ + kOut, kNumbers.room_a, kNumbers.room_b,
                     kNumbers.room_c, 0, quarter, 0, uint32_t(-1));
  }
  int OpponentNear() {
    const uint32_t man = uint32_t(t_.he->player);
    const uint32_t sixth = Ask<uint32_t>(pes_fn_141E532E0) / 6;
    return Ask<uint8_t>(pes_fn_140A4E250, t_.teams, man, kNumbers.opponent_within, uint32_t(uint8_t(sixth)));
  }
  void AnswerTheTurn() {
    answer_.act = kNumbers.act;
    Do(pes_fn_142119D80, answer_at_ + 8);
    answer_.receiver = kNumbers.kind_turn;
    const uint64_t turned = Ask<uint64_t>(pes_fn_140470D60, Plan(), frame_ + kOut, kNumbers.turn_by);
    answer_.how = At<int32_t>(turned);
    answer_.one_two = 1;
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  uint64_t Plan() const { return AddressOf(*t_.plans) + kPlanAngle; }
  void CopyEvent(int back, uint64_t to) {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, events_, back);
    std::memcpy(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(event), kEventBytes);
  }

  PesState& s_;
  const uint64_t entry_, frame_, answer_at_;
  const Thought& t_;
  pes::carrier::Answer& answer_;
  uint64_t events_ = 0, motion_ = 0, ball_ = 0;
  uint32_t man_ = 0;
};

void FirstWayReplaced(PesState& s) {
  bool built;
  {
    Man he(s);
    built = Build(he);
  }
  s.gpr[RAX] = built;
}

}  // namespace

PES_REPLACE_ANSWERS(14212C2C0, FirstWayReplaced, 1, {s.gpr[RDX], sizeof(pes::carrier::Answer)})
