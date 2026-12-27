// The men's bodies, hands and places: on the pitch, in a replay and in a scene.
#include <cmath>
#include <cstring>

#include "pes_match_addresses.hpp"
#include "pes_match_frame.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_objects.hpp"
#include "pes_match_process.hpp"

namespace {

constexpr uint64_t kManId = 0x20, kManAnime = 0x7D8;                   // match::Player: PES's player number; match::AnimePlayer*
constexpr uint64_t kAnimeBody = 0xA08;                                 // AnimePlayer: And::cobra::BodyAnimControl*
constexpr uint64_t kBodyRotations = 0x20, kBodyControl = 0x88, kBodyPlacement = 0x188;
constexpr uint64_t kControlPositions = 0x50;
constexpr uint64_t kPlacementForward = 0xC0, kPlacementPosition = 0xD0;  // the world matrix: its z row (the way he faces), his place
constexpr uint64_t kJointStride = 16;
constexpr uint64_t kHumanModel = 0x148, kHumanBones = 0x150;  // cobra::rc::scene::CharacterImpl; the ring of his finished poses
constexpr uint64_t kModelShown = 0x25;                        // CharacterImpl: a byte
constexpr uint64_t kRingOf = 0x08, kRingSets = 0x08, kRingSetsEnd = 0x10, kRingNext = 0x20;  // manager: its ring; the ring's sets, the next to be written
constexpr uint64_t kFaceHandsHands = 0x48;  // its ring of hands: the left and the right one after the other
constexpr uint64_t kDirector = 0x1436F3F88, kDirectorScene = 0x1E0, kReplayScene = 0x350, kOwnerEntrance = 0x18F38, kOwnerEnding = 0x18F40, kSceneMain = 0xE0, kMainMen = 0xC70, kMainMenEnd = 0xC78;
constexpr uint64_t kSceneManPosition = 0x08, kSceneManHeading_deg = 0x14, kSceneManId = 0x374, kSceneManPlays = 0x41A;
constexpr float kRadPerDegree = 3.14159265f / 180;
constexpr uint64_t kBonesJoints = 0x10;                  // CharacterBonesRotTrans: a rotation and a position, 16 bytes each, for every joint but the body
constexpr int kBodyJoint = 0, kMiddleJoint = 8;          // the body has no bone; it is where the middle joint is

// The set of a ring of poses that was finished last, `back` sets before the next one to be written.
uint64_t FinishedSet(uint64_t manager, uint64_t back) {
  const uint64_t ring = manager ? At<uint64_t>(manager + kRingOf) : 0, sets = ring ? At<uint64_t>(ring + kRingSets) : 0;
  if (!sets) return 0;
  const uint64_t count = (At<uint64_t>(ring + kRingSetsEnd) - sets) / 8;
  return At<uint64_t>(sets + 8 * ((At<uint32_t>(ring + kRingNext) + count - back) % count));
}

void ReadBones(uint64_t bones, pes::MatchMan& out) {
  uint64_t at = At<uint64_t>(bones + kBonesJoints);
  for (int j = kBodyJoint + 1; j < pes::kMatchJoints; ++j, at += 2 * kJointStride) {
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(at), sizeof out.rotation[j]);
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(at + kJointStride), sizeof out.joint[j]);
  }
  std::memcpy(out.joint[kBodyJoint], out.joint[kMiddleJoint], sizeof out.joint[kBodyJoint]);
  out.rotation[kBodyJoint][0] = out.rotation[kBodyJoint][1] = out.rotation[kBodyJoint][2] = 0;
  out.rotation[kBodyJoint][3] = 1;
}

// The scene's player keeps a byte per kind of timing record, 1 while one of that kind runs (0x141F401B0); kinds 1 to 7 are the props the
// referee holds.
constexpr uint64_t kTimingRuns = 0xA80;
constexpr int kFirstProp = 1, kRefereeProps = 7;
uint32_t ReadRefereeProps(uint64_t player) {
  uint32_t held = 0;
  for (int i = 0; player && i < kRefereeProps; ++i) held |= uint32_t(At<uint8_t>(player + kTimingRuns + kFirstProp + i)) << i;
  return held;
}

// Whose place in the frame a man of a scene takes who is no man of the match yet, one who waits to come on: that of the man he comes on for, if that one
// is not in the scene himself, else another's of his side. -1: he does not wait (a substitute on the bench in the walk-out).
int PlaceForScene(const pes::MatchFrame& frame, uint32_t id, const bool (&taken)[pes::kMatchMen]) {
  for (int side = 0; side < 2; ++side) {
    const pes::MatchCoach& coach = frame.coach[side];
    const int first = side * pes::kOnPitch;
    for (int i = 0; i < coach.waiting; ++i) {
      if (coach.man[coach.on[i]].id != id || coach.off[i] >= pes::kOnPitch) continue;
      if (!taken[first + coach.off[i]]) return first + coach.off[i];
      for (int place = 1; place < pes::kOnPitch; ++place)
        if (!taken[first + place]) return first + place;
    }
  }
  return -1;
}

// The index in the frame of the man with this player number; kMatchMen when he is none of them.
int IndexOfMan(const pes::MatchFrame& frame, uint32_t id) {
  int i = 0;
  while (i < pes::kMatchMen && frame.men[i].id != id) ++i;
  return i;
}

// One man of a scene into the frame, when he plays in it and is (or is not) one of the match's men, as asked.
void PlaceSceneMan(uint64_t man, bool of_the_match, bool (&taken)[pes::kMatchMen], pes::MatchFrame& frame) {
  const uint64_t human = man ? At<uint64_t>(man + kSceneManHuman) : 0;
  const uint64_t bones = human && At<uint8_t>(man + kSceneManPlays) ? FinishedSet(At<uint64_t>(human + kHumanBones), 1) : 0;
  if (!bones || At<uint64_t>(bones + kBonesJoints) == 0) return;
  const uint32_t id = At<uint32_t>(man + kSceneManId);
  int i = IndexOfMan(frame, id);
  if ((i < pes::kMatchMen) != of_the_match) return;
  if (!of_the_match && (i = PlaceForScene(frame, id, taken)) < 0) return;
  taken[i] = true;
  pes::MatchMan& out = frame.men[i];
  out.id = id;
  std::memcpy(out.position, reinterpret_cast<const void*>(man + kSceneManPosition), sizeof out.position);
  out.heading_rad = At<float>(man + kSceneManHeading_deg) * kRadPerDegree;
  ReadBones(bones, out);
  out.present = Shown(human);
  ReadHands(At<uint64_t>(man + kSceneManFaceHands), i, frame.hands);
}

// The player of the scene that is on: a goal's, a replay's last one, the walk-in's, or the one after the match (a ceremony, then what is behind the
// result; made at 0x141FD02E0 and 0x141FD0A02). 0: none.
uint64_t ScenePlayer() {
  const uint64_t director = At<uint64_t>(kDirector), owner = At<uint64_t>(kMatchOwner), replay = owner ? At<uint64_t>(owner + kOwnerReplay) : 0;
  uint64_t scene = director ? At<uint64_t>(director + kDirectorScene) : 0;
  if (!scene && replay) scene = At<uint64_t>(replay + kReplayScene);
  if (!scene && owner) scene = At<uint64_t>(owner + kOwnerEntrance);
  if (!scene && owner) scene = At<uint64_t>(owner + kOwnerEnding);
  return scene ? At<uint64_t>(scene + kSceneMain) : 0;
}

}  // namespace

void ReadMan(int index, pes::MatchMan& out) {
  out = {};
  const uint64_t man = At<uint64_t>(kMenSlots + 8 * uint64_t(index));
  const uint64_t anime = man ? At<uint64_t>(man + kManAnime) : 0, body = anime ? At<uint64_t>(anime + kAnimeBody) : 0;
  if (!body) return;
  const uint64_t control = At<uint64_t>(body + kBodyControl), placement = At<uint64_t>(body + kBodyPlacement);
  const uint64_t rotations = At<uint64_t>(body + kBodyRotations), positions = control ? At<uint64_t>(control + kControlPositions) : 0;
  if (!placement || !rotations || !positions) return;
  out.id = At<uint32_t>(man + kManId);
  if (!out.id) return;  // a match being loaded makes the men first and says later who they are
  out.present = 1;
  std::memcpy(out.position, reinterpret_cast<const void*>(placement + kPlacementPosition), sizeof out.position);
  out.heading_rad = std::atan2(At<float>(placement + kPlacementForward), At<float>(placement + kPlacementForward + 8));
  for (uint64_t j = 0; j < uint64_t(pes::kMatchJoints); ++j) {
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(positions + j * kJointStride), sizeof out.joint[j]);
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(rotations + j * kJointStride), sizeof out.rotation[j]);
  }
}

void ReadReplayMan(uint64_t man, pes::MatchMan& out) {
  out = {};
  const uint64_t bones = At<uint64_t>(man + kReplayManBones);
  if (!bones) return;
  out.present = 1;
  out.id = At<uint32_t>(man + kReplayManId);
  std::memcpy(out.position, reinterpret_cast<const void*>(man + kReplayManPosition), sizeof out.position);
  out.heading_rad = At<float>(man + kReplayManHeading);
  ReadBones(bones, out);
}

bool Shown(uint64_t human) {
  const uint64_t model = human ? At<uint64_t>(human + kHumanModel) : 0;
  return model && At<uint8_t>(model + kModelShown);
}

void ReadHands(uint64_t face_hands, int index, pes::MatchHands& out) {
  out.known[index] = 0;
  const uint64_t manager = face_hands ? At<uint64_t>(face_hands + kFaceHandsHands) : 0;
  const uint64_t hands[2] = {FinishedSet(manager, 2), FinishedSet(manager, 1)};
  if (!hands[0] || !hands[1]) return;
  for (int side = 0; side < 2; ++side) {
    const uint64_t wrist = At<uint64_t>(hands[side] + kBonesJoints);
    if (At<float>(wrist + 12) != 1) return;  // not written yet: the wrist is the identity in every finished set
    for (uint64_t j = 0; j < uint64_t(pes::kFingerJoints); ++j)
      std::memcpy(out.finger[index][side][j], reinterpret_cast<const void*>(wrist + 2 * kJointStride * (j + 1)), sizeof out.finger[index][side][j]);
  }
  out.known[index] = 1;
}

// The men a goal's scene moves: they take their players' models over from the match, which goes on with the others.
void ReadScene(pes::MatchFrame& frame) {
  const uint64_t main = ScenePlayer();
  ReadObjects(main, frame);
  ReadNets(frame.nets);
  frame.referee_props = ReadRefereeProps(main);
  if (!main) return;
  bool taken[pes::kMatchMen] = {};
  // The match's own men first, so that one who waits to come on takes a place none of them has.
  for (const bool of_the_match : {true, false})
    for (uint64_t at = At<uint64_t>(main + kMainMen); at < At<uint64_t>(main + kMainMenEnd); at += 8)
      PlaceSceneMan(At<uint64_t>(at), of_the_match, taken, frame);
}
