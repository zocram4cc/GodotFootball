#include "pes_match_objects.hpp"

#include <algorithm>
#include <cstring>

namespace {

// FixDemoMain: its FixDemoCutFile*, and the std::map of its parameters' object records (slot -> record).
constexpr uint64_t kCutFile = 0x10, kRecords = 0xB48;
constexpr uint64_t kEnvironments = 0xAF8, kStadiumShown = 0xB2;  // the std::map of its Env records; in a node: the record's stadiumDisp, u8
constexpr uint64_t kObjects = 0x48;  // cut file: the std::map slot -> ObjectData*
// std::map node: left, parent, right, "is the end", then the key and the value.
constexpr uint64_t kRight = 0x10, kParent = 0x08, kIsEnd = 0x19, kKey = 0x20, kValue = 0x28;
// An object's record in its node (docs/re/pes-re-cutscenes.md 3.3, type 5): shown at all, u16; model and skeleton, char[128].
constexpr uint64_t kRecordShown = 0x32, kRecordModel = 0x50, kRecordSkeleton = 0xD0;
constexpr uint64_t kRecordKind = 0x1D8;  // u8: 2 is a ball (its object owns a draw::Ball at +0xC8)
constexpr uint8_t kBall = 2;
constexpr uint64_t kDataObject = 0x38;                         // ObjectData: FixDemoObject* (0x142BB13F0) once it is loaded
constexpr uint64_t kObjectPosition = 0x08, kObjectRotation = 0x14;  // FixDemoObject: metres; quaternion x, y, z, w

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

bool IsEnd(uint64_t node) { return At<uint8_t>(node + kIsEnd) != 0; }

uint64_t Find(uint64_t head, uint32_t slot) {
  uint64_t node = At<uint64_t>(head + kParent);
  while (!IsEnd(node)) {
    const uint32_t key = At<uint16_t>(node + kKey);
    if (key == slot) return node;
    node = At<uint64_t>(node + (slot < key ? 0 : kRight));
  }
  return 0;
}

void Read(uint64_t node, uint64_t records, pes::MatchFrame& frame) {
  pes::MatchObjects& out = frame.objects;
  if (IsEnd(node)) return;
  Read(At<uint64_t>(node), records, frame);
  const uint64_t record = Find(records, At<uint16_t>(node + kKey)), object = At<uint64_t>(At<uint64_t>(node + kValue) + kDataObject);
  // ponytail: with a skeleton it moves, and its pose is not read; a moving ball leaves the match's own in place, which lies there too.
  const bool shown = record && object && At<uint16_t>(record + kRecordShown) && !At<char>(record + kRecordSkeleton);
  if (shown && !At<char>(record + kRecordModel)) {
    if (At<uint8_t>(record + kRecordKind) == kBall)
      std::memcpy(frame.ball, reinterpret_cast<const void*>(object + kObjectPosition), sizeof frame.ball);
  } else if (shown && out.count < uint32_t(pes::kMatchObjects)) {
    pes::MatchObject& to = out.object[out.count++];
    std::memcpy(to.model, reinterpret_cast<const void*>(record + kRecordModel), sizeof to.model - 1);
    std::memcpy(to.position, reinterpret_cast<const void*>(object + kObjectPosition), sizeof to.position);
    std::memcpy(to.rotation, reinterpret_cast<const void*>(object + kObjectRotation), sizeof to.rotation);
  }
  Read(At<uint64_t>(node + kRight), records, frame);
}

}  // namespace

void ReadObjects(uint64_t player, pes::MatchFrame& frame) {
  pes::MatchObjects& out = frame.objects;
  out = {};
  const uint64_t file = player ? At<uint64_t>(player + kCutFile) : 0, objects = file ? At<uint64_t>(file + kObjects) : 0;
  const uint64_t records = player ? At<uint64_t>(player + kRecords) : 0;
  if (const uint64_t environments = player ? At<uint64_t>(player + kEnvironments) : 0) {
    const uint64_t first = At<uint64_t>(environments);  // the lowest: a cut's later ones change its lens, none the stadium
    out.no_stadium = first != environments && !At<uint8_t>(first + kStadiumShown);
  }
  if (objects && records) Read(At<uint64_t>(objects + kParent), records, frame);
}
