// Between PES's match and match.hpp. 0x140587F40 is (frames out, what asks) -> yes or no.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "match.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                          \
  X(140477130) X(140A627E0) X(140A539D0) X(140A57650) X(141E532D0) X(141E532E0) X(140A57710) X(140A57720) X(140A57450)       \
  X(14046F230) X(140458740) X(140481B00) X(1405082A0) X(140508280) X(140A6CF70) X(140A6E340) X(140A6E5E0) X(140439EF0)       \
  X(1405912D0) X(1406B3C50) X(140581B70) X(1406B4580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::strike_frame::Kick;
using pes::strike_frame::Vec3;
using pes::touch::AddressOf;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kAskingMan = 0x04, kAskingTeams = 0x38, kAskingObject = 0x40;
constexpr uint64_t kLineBearings = 0x247D4, kFirstThere = 0x2470C, kSoonest = 0x24840, kListBytes = 88;
constexpr uint64_t kBoxLine = 0x18, kBoxHalfWidth = 0x1C;
// On the PES stack.
constexpr uint64_t kWorkA = 0x80, kWorkB = 0xF0, kVectorAt = 0x300, kOtherAt = 0x310, kPointAt = 0x320, kFrame = 0x340;
// In the second record.
constexpr uint64_t kAtBall = 0x44, kHim = 0x50, kMoves = 0x5C, kFacing = 0x68, kZero = 0x6C, kFrameOf = 0x6E, kOne = 0x70;

class Asked : public pes::strike_frame::Match {
 public:
  Asked(PesState& s, uint64_t asking)
      : s_(s), asking_(asking), teams_(At<uint64_t>(asking + kAskingTeams)), analysis_(At<uint64_t>(teams_ + pes::touch::kTeamsAnalysis)),
        man_(At<uint32_t>(asking + kAskingMan)) {}

  uint32_t Man() override { return man_; }
  int Side() const { return man_ >= pes::strike_frame::kTeamSize && man_ < pes::strike_frame::kPlayers; }
  void Begin() {
    pes::touch::TeamOf(s_, Side());
    body_ = AddressOf(pes::touch::MotionOf(s_, man_));
  }
  float Pressure() override { return Ask<float>(pes_fn_140477130, body_); }
  float SoonestValue() override {
    const pes::touch::Ranking& all = At<pes::touch::Ranking>(analysis_ + kSoonest);
    return (&all.men[0][0])[all.place[man_] + (man_ < pes::strike_frame::kTeamSize ? 0 : pes::strike_frame::kTeamSize)].value;
  }
  float LineBearing() override { return At<float>(analysis_ + kLineBearings + 4 * uint64_t(int64_t(int32_t(man_)))); }
  float Facing() override { return Motion().facing; }
  uint32_t ManOnTheBall() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t PassedTo() override { return At<uint32_t>(analysis_ + pes::touch::kAnalysisPassedTo); }
  uint32_t FirstToBeThere(int other) override { return At<uint32_t>(analysis_ + kFirstThere + kListBytes * uint64_t(other)); }
  int Action(uint32_t player) override { return pes::touch::DoingOf(s_, player).action; }
  int ActionDetail(uint32_t player) override { return int16_t(pes::touch::DoingOf(s_, player).unknown_34); }
  uint16_t Frame(uint32_t player) override { return pes::touch::DoingOf(s_, player).frame; }
  uint16_t ContactFrame(uint32_t player) override { return pes::touch::DoingOf(s_, player).contact_frame; }
  bool Check539D0() override { return Ask<bool>(pes_fn_140A539D0, teams_, man_, 1.0f, uint8_t{1}); }
  float BallMeasure() override { return Ask<float>(pes_fn_140A57650, BallObject(), 0); }
  float BallHeading() override { return At<float>(Ask<uint64_t>(pes_fn_140A57710, BallObject())); }
  Vec3 BallVelocity() override {
    Ask<void>(pes_fn_140A57450, BallObject(), Slot(kVectorAt), 0);
    Ask<void>(pes_fn_14046F230, Slot(kVectorAt), Slot(kOtherAt));
    // PES measures the first of these for `SlowCourse`; the speed it tests is the ball object's.
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A57720, BallObject()));
  }
  Vec3 BallAhead(int frames) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, BallObject(), frames)); }
  bool IsKick(int action) override { return Ask<bool>(pes_fn_140A6E340, action); }
  bool IsReceive(int action) override { return Ask<bool>(pes_fn_140A6E5E0, action); }
  float FirstValue(int side) override { return At<float>(List(side) + 4); }
  uint32_t FirstMan(int side) override { return At<uint32_t>(List(side)); }
  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }
  int Fps() override { return Ask<int32_t>(pes_fn_141E532E0); }
  void Prepare() override {
    Ask<void>(pes_fn_1406B3C50, Slot(kWorkA));
    Ask<void>(pes_fn_140581B70, Slot(kWorkB));
  }
  float SlowCourse() override { return Run(); }
  float Course() override { return Run(); }
  float AngleToBall(float heading) override { return Ask<float>(pes_fn_140481B00, body_ + offsetof(pes::touch::Motion, facing), heading); }
  int FirstFrame() override { return int8_t(Ask<uint8_t>(pes_fn_1405082A0)); }
  int Frames() override { return Ask<uint8_t>(pes_fn_140508280); }
  float BoxLine() override { return At<float>(Field() + kBoxLine); }
  float BoxHalfWidth() override { return At<float>(Field() + kBoxHalfWidth); }
  Vec3 Position() override { return Motion().at; }
  float Bearing(const Vec3&, const Vec3& to) override {
    At<Vec3>(Slot(kPointAt)) = to;
    return Ask<float>(pes_fn_140439EF0, body_ + offsetof(pes::touch::Motion, at), Slot(kPointAt));
  }
  bool Refused(float value, const Vec3& at, int frame, int sector) override {
    At<Vec3>(Slot(kPointAt)) = at;
    return Ask<bool>(pes_fn_1405912D0, asking_, value, man_, Slot(kPointAt), frame, pes::strike_frame::kNumbers.action_kind, uint8_t{1},
                     sector, uint8_t{0});
  }
  bool Allows(const Vec3& at, int frame, Kick& kick) override {
    const uint64_t record = Slot(kWorkB);
    At<Vec3>(record + kAtBall) = at;
    At<uint16_t>(record + kFrameOf) = uint16_t(frame);
    At<uint8_t>(record + kOne) = 1;
    At<Vec3>(record + kHim) = Motion().at;
    At<float>(record + kFacing) = Motion().facing;
    At<Vec3>(record + kMoves) = Motion().moves;
    At<uint16_t>(record + kZero) = 0;
    const bool allows = Ask<bool>(pes_fn_1406B4580, At<uint64_t>(asking_ + kAskingObject), pes::strike_frame::kNumbers.action_kind, BallObject(),
                                  record, Slot(kWorkA));
    kick = At<Kick>(Slot(kWorkA));
    return allows;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  float Run() {  // where he runs, or looks if he is slower than 0.69 m a second
    constexpr float kSlowest_m_s = 0.6944444f;
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    return Ask<float>(pes_fn_140458740, body_, per_tick);
  }
  const pes::touch::Motion& Motion() const { return At<pes::touch::Motion>(body_); }
  uint64_t List(int side) const { return analysis_ + kSoonest + kListBytes * uint64_t(side); }
  static uint64_t BallObject() { return At<uint64_t>(pes::touch::Main() + pes::touch::kMainBall); }
  static uint64_t Field() { return At<uint64_t>(pes::touch::Main() + pes::touch::kMainField); }

  PesState& s_;
  const uint64_t asking_, teams_, analysis_;
  const uint32_t man_;
  uint64_t body_ = 0;
};

void Run(PesState& s) {
  const uint64_t out = s.gpr[RCX], asking = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = (entry - kFrame) & ~uint64_t{15};
  std::memset(reinterpret_cast<void*>(s.gpr[RSP] + kWorkA), 0, kVectorAt - kWorkA);
  Asked match(s, asking);
  At<int32_t>(out) = -1;
  match.Begin();
  const bool yes = pes::strike_frame::FindStrikeFrame(match, At<int32_t>(out), match.Side());
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140587F40, Run, 1)
