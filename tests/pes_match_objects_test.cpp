#include <gtest/gtest.h>

#include <cstring>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

#include "pes_match_memory.hpp"
#include "pes_match_objects.hpp"
#include "pes_match_process.hpp"

[[noreturn]] void Die(const char* what, unsigned long long at) {
  ADD_FAILURE() << what << " at " << std::hex << at;
  throw std::runtime_error(what);
}

namespace {

// A scene's FixDemoMain with its cut's objects, laid out as in PES's memory: two maps by slot, the cut file's objects and the records.
class SceneBalls : public testing::Test {
 protected:
  uint64_t New(size_t bytes) { return reinterpret_cast<uint64_t>(blocks_.emplace_back(bytes / 8 + 1).data()); }

  struct Object {
    uint32_t slot;
    uint64_t object, drawn;
    uint64_t record;  // its node in the records' map
  };

  // A ball: `local` is the record's own place (in a hand, an offset of centimetres), `placed` where PES draws it.
  Object Ball(uint32_t slot, const float (&local)[3], const float (&placed)[3], bool shown, const char* skeleton = "") {
    Object out{.slot = slot, .object = New(0x198), .drawn = New(0x40), .record = New(0x30 + 444)};
    const uint64_t place = New(12), turn = New(16);
    const float quarter[4] = {0, 0.7071068f, 0, 0.7071068f};
    std::memcpy(reinterpret_cast<void*>(place), placed, 12);
    std::memcpy(reinterpret_cast<void*>(turn), quarter, 16);
    std::memcpy(reinterpret_cast<void*>(out.object + 0x08), local, 12);
    Store(out.object + 0x88, place);
    Store(out.object + 0xA0, turn);
    Store(out.object + 0xC8, out.drawn);
    Store<uint8_t>(out.drawn + 0x14, shown);
    Store<uint16_t>(out.record + 0x32, 1);                 // disp
    Store<uint8_t>(out.record + 0x30 + 0x1A8, 2);          // a ball
    std::strcpy(reinterpret_cast<char*>(out.record + 0x30 + 0xA0), skeleton);
    return out;
  }

  // A std::map of MSVC's from the slots in rising order, as a chain to the right.
  uint64_t Map(const std::vector<std::pair<uint32_t, uint64_t>>& nodes) {
    const uint64_t head = New(0x40);
    Store<uint8_t>(head + kNodeIsNil, 1);
    uint64_t parent = head, link = head + kNodeParent;
    for (const auto& [slot, node] : nodes) {
      Store(node + kNodeLeft, head);
      Store(node + kNodeRight, head);
      Store(node + kNodeParent, parent);
      Store<uint8_t>(node + kNodeIsNil, 0);
      Store<uint16_t>(node + 0x20, uint16_t(slot));
      Store(link, node);
      parent = node, link = node + kNodeRight;
    }
    if (nodes.empty()) Store(head + kNodeParent, head);
    return head;
  }

  const pes::MatchFrame& Read(const std::vector<Object>& objects) {
    std::vector<std::pair<uint32_t, uint64_t>> loaded, records;
    for (const Object& o : objects) {
      const uint64_t node = New(0x30), data = New(0x40);
      Store(node + 0x28, data);
      Store(data + 0x38, o.object);
      loaded.emplace_back(o.slot, node);
      records.emplace_back(o.slot, o.record);
    }
    const uint64_t player = New(0xB60), file = New(0x60);
    Store(player + 0x10, file);
    Store(file + 0x48, Map(loaded));
    Store(player + 0xB48, Map(records));
    frame_.ball[0] = kMatchBall[0], frame_.ball[1] = kMatchBall[1], frame_.ball[2] = kMatchBall[2];
    ReadObjects(player, frame_);
    return frame_;
  }

  static constexpr float kMatchBall[3] = {52.8f, 0.11f, 1.4f};  // in the net
  pes::MatchFrame frame_;
  std::deque<std::vector<uint64_t>> blocks_;
};

TEST_F(SceneBalls, ABallInAScorersHandIsToldWherePesDrawsItAndNotAtItsOffsetOnHim) {
  const float offset[3] = {0.05f, 0, -0.12f}, hand[3] = {12.3f, 1.1f, -3.4f};
  const pes::MatchFrame& frame = Read({Ball(0, offset, hand, true)});
  ASSERT_EQ(frame.objects.balls, 1u);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].position[0], hand[0]);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].position[1], hand[1]);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].position[2], hand[2]);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].rotation[1], 0.7071068f);
  EXPECT_FLOAT_EQ(frame.ball[0], kMatchBall[0]) << "the match's ball is where it was";
  EXPECT_FLOAT_EQ(frame.ball[2], kMatchBall[2]);
}

TEST_F(SceneBalls, ABallWithAClipOfItsOwnIsToldToo) {
  const float offset[3] = {}, foot[3] = {-0.05f, 0.11f, -0.3f};
  const pes::MatchFrame& frame = Read({Ball(10, offset, foot, true, "cpk_dat/common/demo/fixdemoobj/ball_anim_skel.ask")});
  ASSERT_EQ(frame.objects.balls, 1u);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].position[2], foot[2]);
  EXPECT_EQ(frame.moved.count, 0u) << "it has no model of its own to move";
}

TEST_F(SceneBalls, OfTwoThatTakeTurnsOnlyTheOnePesShowsIsTold) {
  const float origin[3] = {}, net[3] = {-52.19f, 0.1f, -1.45f}, hand[3] = {-50, 1, -1};
  const pes::MatchFrame& frame = Read({Ball(0, net, net, false), Ball(1, origin, hand, true)});
  ASSERT_EQ(frame.objects.balls, 1u);
  EXPECT_EQ(frame.objects.ball[0].slot, 1u);
  EXPECT_FLOAT_EQ(frame.objects.ball[0].position[1], hand[1]);
}

// A bottle in a man's hand: its record holds the offset from the hand, its draw::DemoObject the switch.
TEST_F(SceneBalls, AnObjectThatHangsOnAManIsToldWherePesDrawsIt) {
  const float offset[3] = {0.02f, -0.05f, 0}, hand[3] = {-20.5f, 1.3f, 30};
  Object bottle = Ball(80, offset, hand, false);
  Store<uint8_t>(bottle.record + 0x30 + 0x1A8, 0);  // no ball
  std::strcpy(reinterpret_cast<char*>(bottle.record + 0x30 + 0x20), "petbottle.fpk");
  const uint64_t drawn = New(0x18);
  Store(bottle.object + 0xB8, drawn);
  Store<uint8_t>(drawn + 0x14, 1);
  const pes::MatchFrame& frame = Read({bottle});
  ASSERT_EQ(frame.objects.count, 1u);
  EXPECT_STREQ(frame.objects.object[0].model, "petbottle.fpk");
  EXPECT_FLOAT_EQ(frame.objects.object[0].position[0], hand[0]);
  EXPECT_FLOAT_EQ(frame.objects.object[0].position[1], hand[1]);
  EXPECT_FLOAT_EQ(frame.objects.object[0].rotation[1], 0.7071068f);
  Store<uint8_t>(drawn + 0x14, 0);
  EXPECT_EQ(Read({bottle}).objects.count, 0u) << "PES keeps it off";
}

// match::Match +0x7B0: match::BallControl, +0x20 the sim ball, +0x2B8 its draw::Ball, +0x14 the switch.
TEST_F(SceneBalls, TheMatchsBallIsShownWhilePesDrawsIt) {
  const uint64_t match = New(0x7C0), control = New(0x28), ball = New(0x2C0), drawn = New(0x40);
  Store(match + 0x7B0, control);
  Store<uint64_t>(control, 0x1425988B0);
  Store(control + 0x20, ball);
  Store(ball + 0x2B8, drawn);
  Store<uint8_t>(drawn + 0x14, 1);
  EXPECT_TRUE(MatchBallShown(match));
  Store<uint8_t>(drawn + 0x14, 0);
  EXPECT_FALSE(MatchBallShown(match)) << "PES keeps it off";
}

}  // namespace
