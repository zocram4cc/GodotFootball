#include "pes_match_objects.hpp"

#include <algorithm>
#include <cstring>

#include "pes_match_addresses.hpp"
#include "pes_match_memory.hpp"
#include "pes_match_process.hpp"
namespace {

// The match's ball as drawn: match::BallControl, the sim ball it holds, that one's draw::Ball (0x1404249D0, 0x14086D570).
constexpr uint64_t kMatchBallControl = 0x7B0, kBallControlVtable = 0x1425988B0, kControlSimBall = 0x20, kSimBallDrawn = 0x2B8;

// FixDemoMain: its FixDemoCutFile*, and the std::map of its parameters' object records (slot -> record).
constexpr uint64_t kCutFile = 0x10, kRecords = 0xB48;
constexpr uint64_t kEnvironments = 0xAF8, kShown = 0xB2;  // the std::map of its Env records; in a node: the record's packed flags
constexpr uint64_t kObjects = 0x48;  // cut file: the std::map slot -> ObjectData*
// In its std::map nodes.
constexpr uint64_t kKey = 0x20, kValue = 0x28;
// An object's record in its node (docs/re/pes-re-cutscenes.md 3.3, type 5): shown at all, u16; model and skeleton, char[128].
constexpr uint64_t kRecordShown = 0x32, kRecordModel = 0x50, kRecordSkeleton = 0xD0;
constexpr uint64_t kRecordKind = 0x1D8;  // u8: 2 is a ball (its object owns a draw::Ball at +0xC8)
constexpr uint8_t kBall = 2;
constexpr uint64_t kDataObject = 0x38;  // ObjectData: FixDemoObject* (0x142BB13F0) once it is loaded
// What draws an object without a skeleton: a ball's draw::Ball, another's draw::DemoObject, each with a switch (0x141EBE000, 0x1423E27F0).
constexpr uint64_t kObjectBall = 0xC8, kObjectModel = 0xB8, kDemoObjectShown = 0x14;
// Where PES draws them, which the object's update works out from the record's place, the man or object it hangs on, the scene's offset and its
// own animation (0x141F3D820, 0x141F828F0). Each points to the value: metres; quaternion x, y, z, w. FixDemoObject +0x08 is only the record's.
constexpr uint64_t kPlace = 0x88, kTurn = 0xA0;
// One with a skeleton: where it is drawn, its draw::DemoCharacter and the animation that moves that (0x141F82F10, 0x1423E2A90).
constexpr uint64_t kDrawnPosition = 0x68, kDrawnRotation = 0x74, kCharacter = 0xC0, kAnimation = 0xD0;
constexpr uint64_t kCharacterPoses = 0x08, kCharacterShown = 0x2C;                              // the ring of its poses; a byte
constexpr uint64_t kAnimationClip = 0x100, kClipSkeleton = 0x20, kSkeletonJoints = 0xF8;  // as PES counts its joints, 0x141AFF0D0
constexpr uint64_t kJointBytes = 32, kJointPosition = 16;
constexpr uint64_t kRingOf = 0x08, kRingSets = 0x08, kRingSetsEnd = 0x10, kRingNext = 0x20;  // manager: its ring; the ring's sets, the next to be written


bool IsEnd(uint64_t node) { return At<uint8_t>(node + kNodeIsNil) != 0; }

uint64_t Find(uint64_t head, uint32_t slot) {
  uint64_t node = At<uint64_t>(head + kNodeParent);
  while (!IsEnd(node)) {
    const uint32_t key = At<uint16_t>(node + kKey);
    if (key == slot) return node;
    node = At<uint64_t>(node + (slot < key ? kNodeLeft : kNodeRight));
  }
  return 0;
}

void ReadMoved(uint32_t slot, uint64_t record, uint64_t object, pes::MatchMoved& out) {
  const uint64_t character = At<uint64_t>(object + kCharacter), animation = At<uint64_t>(object + kAnimation);
  if (!character || !animation || !At<uint8_t>(character + kCharacterShown)) return;
  const uint64_t clip = At<uint64_t>(animation + kAnimationClip), skeleton = clip ? At<uint64_t>(clip + kClipSkeleton) : 0;
  const uint64_t set = FinishedSet(At<uint64_t>(character + kCharacterPoses), 1), joints = set ? At<uint64_t>(set + kSetJoints) : 0;
  const uint32_t count = skeleton ? At<uint32_t>(skeleton + kSkeletonJoints) : 0;
  if (!joints || out.count == uint32_t(pes::kMovedObjects) || out.joints + count > uint32_t(pes::kMovedJoints)) return;
  pes::MovedObject& to = out.object[out.count++];
  to = {.slot = slot, .first = out.joints, .joints = count};
  std::memcpy(to.model, reinterpret_cast<const void*>(record + kRecordModel), sizeof to.model - 1);
  std::memcpy(to.skeleton, reinterpret_cast<const void*>(record + kRecordSkeleton), sizeof to.skeleton - 1);
  std::memcpy(to.position, reinterpret_cast<const void*>(object + kDrawnPosition), sizeof to.position);
  std::memcpy(to.rotation, reinterpret_cast<const void*>(object + kDrawnRotation), sizeof to.rotation);
  for (uint32_t j = 0; j < count; ++j, ++out.joints) {
    std::memcpy(out.rotation[out.joints], reinterpret_cast<const void*>(joints + j * kJointBytes), sizeof out.rotation[0]);
    std::memcpy(out.joint[out.joints], reinterpret_cast<const void*>(joints + j * kJointBytes + kJointPosition), sizeof out.joint[0]);
  }
}

void CopyPlace(uint64_t object, float (&position)[3], float (&rotation)[4]) {
  std::memcpy(position, reinterpret_cast<const void*>(At<uint64_t>(object + kPlace)), sizeof position);
  std::memcpy(rotation, reinterpret_cast<const void*>(At<uint64_t>(object + kTurn)), sizeof rotation);
}

// A scene's ball is shown by its draw::Ball's switch alone: PES sets it from the record, the cut's start and end and its display times.
void ReadBall(uint32_t slot, uint64_t object, pes::MatchObjects& out) {
  const uint64_t ball = At<uint64_t>(object + kObjectBall);
  if (!ball || !At<uint8_t>(ball + kDrawBallShown) || out.balls == uint32_t(pes::kSceneBalls)) return;
  pes::SceneBall& to = out.ball[out.balls++];
  to.slot = slot;
  CopyPlace(object, to.position, to.rotation);
}

// An object that stands still or hangs on a man or another object, by its draw::DemoObject's switch.
void ReadRigid(uint64_t record, uint64_t object, pes::MatchObjects& out) {
  const uint64_t drawn = At<uint64_t>(object + kObjectModel);
  if (!drawn || !At<uint8_t>(drawn + kDemoObjectShown) || out.count == uint32_t(pes::kMatchObjects)) return;
  pes::MatchObject& to = out.object[out.count++];
  std::memcpy(to.model, reinterpret_cast<const void*>(record + kRecordModel), sizeof to.model - 1);
  CopyPlace(object, to.position, to.rotation);
}

void Read(uint64_t node, uint64_t records, pes::MatchFrame& frame) {
  pes::MatchObjects& out = frame.objects;
  if (IsEnd(node)) return;
  Read(At<uint64_t>(node + kNodeLeft), records, frame);
  const uint64_t record = Find(records, At<uint16_t>(node + kKey)), object = At<uint64_t>(At<uint64_t>(node + kValue) + kDataObject);
  if (record && object) {
    if (At<uint8_t>(record + kRecordKind) == kBall) {
      ReadBall(At<uint16_t>(node + kKey), object, out);
    } else if (At<char>(record + kRecordModel)) {
      // A record may name a skeleton and PES still draw the model as a rigid one: the television camera of goal_celebrate_0278, on its man's shoulder.
      if (!At<char>(record + kRecordSkeleton) || !At<uint64_t>(object + kCharacter))
        ReadRigid(record, object, out);
      else if (At<uint16_t>(record + kRecordShown))
        ReadMoved(At<uint16_t>(node + kKey), record, object, frame.moved);
    }
  }
  Read(At<uint64_t>(node + kNodeRight), records, frame);
}

}  // namespace

uint64_t FinishedSet(uint64_t manager, uint64_t back) {
  const uint64_t ring = manager ? At<uint64_t>(manager + kRingOf) : 0, sets = ring ? At<uint64_t>(ring + kRingSets) : 0;
  if (!sets) return 0;
  const uint64_t count = (At<uint64_t>(ring + kRingSetsEnd) - sets) / 8;
  return At<uint64_t>(sets + 8 * ((At<uint32_t>(ring + kRingNext) + count - back) % count));
}

bool MatchBallShown(uint64_t match) {
  const uint64_t control = match ? At<uint64_t>(match + kMatchBallControl) : 0;
  if (!control) return false;
  if (At<uint64_t>(control) != kBallControlVtable) Die("the match's ball has no control", control);
  const uint64_t ball = At<uint64_t>(control + kControlSimBall), drawn = ball ? At<uint64_t>(ball + kSimBallDrawn) : 0;
  return drawn && At<uint8_t>(drawn + kDrawBallShown);
}

void ReadObjects(uint64_t player, pes::MatchFrame& frame) {
  pes::MatchObjects& out = frame.objects;
  out = {};
  frame.moved.count = frame.moved.joints = 0;
  const uint64_t file = player ? At<uint64_t>(player + kCutFile) : 0, objects = file ? At<uint64_t>(file + kObjects) : 0;
  const uint64_t records = player ? At<uint64_t>(player + kRecords) : 0;
  if (const uint64_t environments = player ? At<uint64_t>(player + kEnvironments) : 0) {
    const uint64_t first = At<uint64_t>(environments);  // the lowest: a cut's later ones change its lens, none the stadium
    if (first != environments) {
      uint8_t record[pes::kShownBytes];
      std::memcpy(record, reinterpret_cast<const void*>(first + kShown), sizeof record);
      out.hidden = pes::SceneHidden(record);
    }
  }
  if (objects && records) Read(At<uint64_t>(objects + kNodeParent), records, frame);
}
