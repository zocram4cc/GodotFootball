// Between PES's match and penalty.hpp (0x142114940).
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "penalty.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140A48A10) X(140A48910) X(140A489F0) X(140A3E190) X(140A55D40) X(140590C90) X(140470EB0) X(140A6E450) X(140508280) X(140A6CF70) X(14058BCF0) \
  X(140588B60) X(140506BA0) X(142112A50) X(140A92530) X(141E532E0) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x108;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kBrainDoing = 0x08, kBrainWay = 0x14;
constexpr uint64_t kTurnPlayer = 0x04, kTurnButtonShown = 0x28, kTurnMatch = 0x38, kMatchScene = 0xE0;
constexpr uint64_t kSceneKind = 0x00, kSceneStart = 0x10, kSceneState = 0x1C;  // INF
constexpr int32_t kSceneKicked = 5, kSceneLeavesHim = 6;                       // INF
constexpr uint64_t kPlayFrame = 0x1198, kPlayRecorded = 0x1312, kPlayKicker = 0x173C;  // of PES's match
constexpr uint64_t kMainControllers = 0x180;
constexpr uint64_t kActionMotion = 0x01, kActionMark = 0x1A, kActionNow = 0x1C;  // of what 0x140A48910 gives
constexpr uint64_t kRecordState = 0x14, kMotionAt = 0x55C;
// What he is told, in the record the pad is made from.
constexpr uint64_t kToldSpot = 0x1988, kToldSave = 0x1995, kToldSaveFirst = 0x1996, kToldSaveSecond = 0x1997, kToldSaveRecorded = 0x1998,
                   kToldSaveThird = 0x199A, kToldSaveAt = 0x19A0, kToldDice = 0x19C0;
// The arguments the keeper's thought gets beside these: a button's byte and the record.
class Keeper {
 public:
  explicit Keeper(PesState& s, uint64_t entry)
      : s_(s), brain_(s.gpr[RCX]), turn_(s.gpr[RDX]), told_(s.gpr[R8]), button_(s.gpr[R9]), record_(At<uint64_t>(entry + 0x28)),
        me_(At<uint32_t>(turn_ + kTurnPlayer)) {}

  int Doing() const { return At<int32_t>(brain_ + kBrainDoing); }
  void Choose(int doing) { At<int32_t>(brain_ + kBrainDoing) = doing; }
  int Way() const { return At<int8_t>(brain_ + kBrainWay); }
  void KeepTheWay(int way) { At<int8_t>(brain_ + kBrainWay) = int8_t(way); }

  void LookAtTheKick() {
    at_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), me_) + kMotionAt;
    match_scene_ = At<uint64_t>(At<uint64_t>(turn_ + kTurnMatch) + kMatchScene);
    scene_ = Scene();
    play_ = At<uint64_t>(Main() + kMainMatch);
  }
  bool IsAPersons() {
    const uint32_t side = me_ >= kTeamSize && me_ < kPlayers;
    return CallFromPesFrame<bool>(s_, pes_fn_140A55D40, At<uint64_t>(Main() + kMainControllers), side, 3);
  }
  bool IsKicked() const { return At<int32_t>(scene_ + kSceneKind) == kSceneKicked; }
  uint32_t FramesSinceTheKick() const { return At<uint32_t>(play_ + kPlayFrame) - At<uint32_t>(scene_ + kSceneStart); }
  float FramesOfTheKick() {
    const uint32_t now = At<uint32_t>(play_ + kPlayFrame);
    return float(now - At<uint32_t>(Scene() + kSceneStart));
  }
  bool SceneLeavesHimAlone() { return At<int32_t>(Scene() + kSceneState) == kSceneLeavesHim; }
  float FramesASecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }

  bool HasAKicker() const { return At<uint32_t>(play_ + kPlayKicker) < kPlayers; }
  int KickersAction() {
    kicker_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), At<uint32_t>(play_ + kPlayKicker));
    return At<uint8_t>(kicker_ + kActionMotion);
  }
  uint32_t KickersMotionNow() const { return At<uint16_t>(kicker_ + kActionNow); }
  uint32_t KickersMotionMark() const { return At<uint16_t>(kicker_ + kActionMark); }
  bool CannotAct() {
    const uint64_t action = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), me_);
    if (CallFromPesFrame<bool>(s_, pes_fn_140A6E450, int32_t(At<int8_t>(action + kActionMotion)))) return true;
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), me_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E450, At<int32_t>(record + kRecordState));
  }
  bool ButtonShows(int what) const {
    const uint64_t shown = At<uint64_t>(turn_ + kTurnButtonShown);
    if (shown == 0) return false;
    const uint8_t byte = At<uint8_t>(shown);
    return byte < 248 && (byte & 127) == what;
  }
  bool ButtonIsDown() const { return At<uint8_t>(button_) != 0; }

  int Draw(int ways) { return CallFromPesFrame<int8_t>(s_, pes_fn_140A92530, At<uint64_t>(told_ + kToldDice), ways); }
  void TellHimToStay() { At<float>(told_ + kToldSpot + 4) = -1.f; }  // the spot's height says there is none
  void SendToASpot(float way_deg, float metres) {
    if (told_ + kToldSpot != at_) At<Vec3>(told_ + kToldSpot) = At<Vec3>(at_);
    CallFromPesFrame(s_, pes_fn_140470EB0, told_ + kToldSpot, way_deg, metres);
  }
  bool CanSaveThatWay(float way_deg) {
    int32_t unused = 0;
    uint8_t flag = 0;
    return CallFromPesFrame<bool>(s_, pes_fn_140590C90, turn_, me_, way_deg, AddressOf(unused), AddressOf(flag), uint8_t(1));
  }

  const Vec3& BallIn(uint32_t frames) { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, At<uint64_t>(Main() + kMainBall), frames)); }
  float GoalLine() const { return At<float>(At<uint64_t>(Main() + kMainField)); }       // the ball's x past which it is there (INF)
  float GoalSide() const { return At<float>(At<uint64_t>(Main() + kMainField) + 8); }   // across from the middle (INF: the post)
  uint32_t UsualFrames() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140508280); }
  float Z() const { return At<Vec3>(at_).z; }

  bool SavesStanding(uint32_t frames) {
    how_ = 0, first_ = 0, other_ = 0, second_ = 0;
    int32_t from = int32_t(frames), until = int32_t(frames);
    return CallFromPesFrame<bool>(s_, pes_fn_14058BCF0, AddressOf(how_), AddressOf(from), record_, AddressOf(until), AddressOf(other_), AddressOf(first_),
                                  AddressOf(second_), turn_, told_, uint8_t(0));
  }
  bool NeedsMore() const { return how_ < 0; }
  void TellTheStandingSave() {
    At<uint8_t>(told_ + kToldSave) = uint8_t(how_);
    At<uint8_t>(told_ + kToldSaveFirst) = first_;
    At<uint8_t>(told_ + kToldSaveRecorded) = At<uint8_t>(record_ + kPlayRecorded);
  }
  bool Dives() {
    meets_ = {};
    third_ = 0, first_ = 0, second_ = 0;
    return CallFromPesFrame<bool>(s_, pes_fn_140588B60, AddressOf(how_), record_, turn_, AddressOf(meets_), AddressOf(third_), AddressOf(first_),
                                  AddressOf(second_), uint8_t(0));
  }
  void TellTheDive() {
    At<uint8_t>(told_ + kToldSave) = uint8_t(how_);
    At<uint8_t>(told_ + kToldSaveFirst) = first_;
    At<uint8_t>(told_ + kToldSaveSecond) = second_;
    At<uint8_t>(told_ + kToldSaveThird) = third_;
    At<Vec3>(told_ + kToldSaveAt) = meets_;
  }
  // late: the ball is wide of him; otherwise it comes at him and the standing search's answer is handed on
  bool SavesOtherwise(bool late) { return CallFromPesFrame<bool>(s_, pes_fn_140506BA0, turn_, uint8_t(late), uint8_t(late ? 0 : how_)); }
  void DoAsAnyKeeper() { CallFromPesFrame(s_, pes_fn_142112A50, brain_, turn_, told_, button_, record_); }

 private:
  uint64_t Scene() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, match_scene_, 0); }

  PesState& s_;
  const uint64_t brain_, turn_, told_, button_, record_;
  const uint32_t me_;
  uint64_t at_ = 0, match_scene_ = 0, scene_ = 0, play_ = 0, kicker_ = 0;
  int32_t how_ = 0;
  uint8_t first_ = 0, second_ = 0, third_ = 0, other_ = 0;
  Vec3 meets_{};
};

// (the keeper's thought, whose turn, what he is told, a button's byte, the record)
void AtAPenalty(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  pes::keeper_penalty::AtThePenalty(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142114940, AtAPenalty, {s.gpr[RCX] + kBrainDoing, 0x10}, {s.gpr[R8] + kToldSpot, 0x40})
