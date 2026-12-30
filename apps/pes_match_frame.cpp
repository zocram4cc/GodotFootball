// One frame for Godot: what PES's logic frame left, gathered from the match, the replay or the scene that is on the screen.
#include "pes_match_frame.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <string>

#include "os/program.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_builds.hpp"
#include "pes_match_camera.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_debug.hpp"
#include "pes_match_files.hpp"
#include "pes_match_flow.hpp"
#include "pes_match_objects.hpp"
#include "pes_match_popups.hpp"
#include "pes_match_process.hpp"
#include "pes_match_sound.hpp"
#include "pes_match_teams.hpp"
#include "pes/match_report.hpp"

namespace {

constexpr uint64_t kWorldBall = 0x118, kBallReferenceVtable = 0x14259AFB0;  // the reference to the ball's record in the cameras' maker
// The camera (docs/ports/pes-port-MatchCamera.md): a list of views, the last one is on the screen (0x141EAFDD0).
constexpr uint64_t kViews = 0x1437F4A08, kViewCount = 0x1437F4A10;            // the list's end node (its +8: the last node), and its length
constexpr uint64_t kNodeBefore = 0x08, kNodeView = 0x10, kViewCamera = 0x10;  // view: its cobra::rc::camera::CameraImpl
constexpr uint64_t kCameraEye = 0x10, kCameraTarget = 0x1C, kCameraUp = 0x28, kCameraNear = 0x34, kCameraFar = 0x38, kCameraFov = 0x40;
constexpr uint64_t kCameraMoved = 0x58;  // a byte, by 0x141EAF630: 0 when the eye went 4 m or more in this frame, or its owner says it cut
constexpr uint64_t kReplayView = 0x20, kReplayBall = 0x170, kReplayMen = 0x178;        // match::ReplayBall, 25 match::ReplayHuman in the men's order
constexpr uint64_t kReplayBallPosition = 0x20, kReplayBallRotation = 0x2C;  // 0x14217C9B0 turns it between two recorded ones
constexpr uint64_t kReplayBallDrawn = 0x18;                                 // its draw::Ball (0x14217C870)
constexpr uint64_t kBallVtable = 0x14259AF10, kBallData = 0x10;     // Copy<BallInfo> and the memory of its two copies (0x14042F230), a place of its own
constexpr uint64_t kBallPosition = 0x8C, kBallRotation = 0x98;       // in there: sample 0 of the ball's predicted path: where it is now

uint64_t ViewOnScreen() {
  return At<uint64_t>(kViewCount) ? At<uint64_t>(At<uint64_t>(At<uint64_t>(kViews) + kNodeBefore) + kNodeView) : 0;
}

// The replay whose picture is on the screen, or 0.
uint64_t ReplayOnScreen() {
  const uint64_t owner = At<uint64_t>(kMatchOwner), replay = owner ? At<uint64_t>(owner + kOwnerReplay) : 0;
  return replay && At<uint64_t>(replay + kReplayView) == ViewOnScreen() ? replay : 0;
}

// ponytail: a wipe uncovers with a movie of PES's, which nothing here plays: its picture goes at once.
float KeptPicture() {
  float kept = 0;
  for (uint64_t fade : ScreenFades()) {
    if (!fade) continue;
    const uint64_t kind = At<uint64_t>(fade);
    if (kind != kCrossFadeVtable && kind != kWipeVtable) continue;
    const int32_t state = At<int32_t>(fade + kFadeState);
    if (state == kFadeKeeps) return 1;
    if (state == kFadeGoes && kind == kCrossFadeVtable)
      kept = std::max(kept, 1 - (At<float>(fade + kFadeElapsed_s) + At<float>(fade + kFadeAhead_s)) / At<float>(fade + kFadeLasts_s));
  }
  return kept;
}

void ReadCamera(pes::MatchCamera& out) {
  static uint64_t last = 0;
  out = {};
  out.stands = Stands();
  out.scene_exposure = SceneExposure();
  const uint64_t view = ViewOnScreen();
  if (!view) return;
  const uint64_t camera = At<uint64_t>(view + kViewCamera);
  std::memcpy(out.eye, reinterpret_cast<const void*>(camera + kCameraEye), sizeof out.eye);
  std::memcpy(out.target, reinterpret_cast<const void*>(camera + kCameraTarget), sizeof out.target);
  std::memcpy(out.up, reinterpret_cast<const void*>(camera + kCameraUp), sizeof out.up);
  out.fov_rad = At<float>(camera + kCameraFov);
  out.near_m = At<float>(camera + kCameraNear);
  out.far_m = At<float>(camera + kCameraFar);
  out.moved = camera == last && At<uint8_t>(camera + kCameraMoved);
  out.kept = KeptPicture();
  last = camera;
}

void Write(const pes::MatchFrame& frame) {
  if (!os::WriteOut(&frame, sizeof frame)) std::_Exit(0);  // the reader is gone
}

// The owner can take the match down (state 0x15) and build another one (0 to 0xD). PES shows its loading screen then: there is nothing to draw.
constexpr uint8_t kEntrance = 0x0E, kTakesDown = 0x15;
bool MatchStands() {
  const uint8_t state = At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerState);
  const uint64_t match = At<uint64_t>(kMatchSlot);
  return state >= kEntrance && state < kTakesDown && match && Ball() && At<uint64_t>(kMenSlots);
}

// What PES's sound has done since the last frame; what this one has no room for waits for the next.
void TellSound(pes::MatchCues& cues) {
  const auto put = [](const std::string& from, auto& to) {
    if (from.size() < sizeof to) std::strcpy(to, from.c_str());
    else std::fprintf(stderr, "pes_match: frame %d: too long for the frame: %s\n", g_frame_number, from.c_str()), to[0] = 0;
  };
  std::deque<SoundEvent>& events = SoundEvents();
  for (cues.count = 0; cues.count < pes::MatchCues::kMost && !events.empty(); events.pop_front()) {
    const SoundEvent& from = events.front();
    pes::MatchCue& to = cues.cue[cues.count++] = {.handle = from.handle, .value = from.volume, .ms = from.ms, .kind = pes::MatchCue::Kind(from.kind)};
    put(from.name, to.name);
    for (size_t i = 0; i < from.labels.size() && i < std::size(to.label); ++i) put(from.labels[i].second, to.label[i]);
  }
  cues.banks = 0;
  for (const std::string& bank : OpenSoundBanks())
    if (cues.banks < pes::MatchCues::kBanks) put(bank, cues.bank[cues.banks++]);
}

void ReadReport(pes::MatchReport& out) {
  constexpr uint64_t kGameEvents = 0x2A28, kEventsInBlock = 0x10, kEventsHeader = 8, kStatistics = 0x750D0;  // registry::EventInfo
  constexpr uint64_t kNames = kTeams + 0x1308, kShirts = kTeams + 0x138 + 0x29A, kShirtsStride = 0x690, kAreaSteps = 0x1425B69E0;
  const uint64_t events = At<uint64_t>(At<uint64_t>(At<uint64_t>(kGameSlot) + kGameEvents) + kEventsInBlock) + kEventsHeader;
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams);
  pes::ReportTeams teams;
  teams.names = Bytes(data + kNames);
  for (int side = 0; side < 2; ++side) {
    teams.shirts[side] = Bytes(data + kShirts + kShirtsStride * uint64_t(side));
    if (const uint64_t squad = SquadRecord(side)) teams.squads[side] = Bytes(squad);
  }
  teams.area_steps = reinterpret_cast<const float*>(kAreaSteps);
  pes::ReadMatchReport(reinterpret_cast<const uint8_t*>(events + kStatistics), teams, out);
}

// What this frame tells besides the pictures of the men and the ball.
void ReadNews(int number, float frame_ms, pes::MatchFrame& frame) {
  frame.number = uint32_t(number);
  frame.objects.hidden = frame.objects.count = frame.objects.balls = 0;
  frame.moved.count = frame.moved.joints = 0;
  frame.stadium = At<uint32_t>(At<uint64_t>(kPreReadStadium) + kStadiumId);
  frame.screens = Screens();
  ReadSurroundings(frame);
  frame.over = WaitsAfterTheMatch();
  frame.at_break = WaitsAtBreak() && !frame.over;
  ReadReport(frame.report);
  if (!CoachPlanOpen()) ReadHud(frame.hud);
  ReadCoachBoard(frame.coach);
  ReadPopups(frame.popups);
  ReadDebug(g_files.Report(frame_ms), frame.debug);
  g_files.TellCuts(frame.cuts);
  TellSound(frame.cues);
}

// The ball and the men of a replay, which are objects of its own.
void ReadReplay(uint64_t replay, pes::MatchFrame& frame) {
    const uint64_t ball = At<uint64_t>(replay + kReplayBall);
    std::memcpy(frame.ball, reinterpret_cast<const void*>(ball + kReplayBallPosition), sizeof frame.ball);
    std::memcpy(frame.ball_rotation, reinterpret_cast<const void*>(ball + kReplayBallRotation), sizeof frame.ball_rotation);
    const uint64_t drawn = At<uint64_t>(ball + kReplayBallDrawn);
    frame.ball_shown = drawn && At<uint8_t>(drawn + kDrawBallShown);
    for (int i = 0; i < pes::kMatchMen; ++i) {
      const uint64_t man = At<uint64_t>(replay + kReplayMen + 8 * uint64_t(i));
      ReadReplayMan(man, frame.men[i]);
      frame.men[i].present &= Shown(At<uint64_t>(man + kReplayManHuman));
      ReadHands(At<uint64_t>(man + kReplayManFaceHands), i, frame.hands);
    }
}

// The ball and the men of the match, and of the scene that is played over them.
void ReadPlay(pes::MatchFrame& frame) {
  const uint64_t ball = Ball();
  std::memcpy(frame.ball, reinterpret_cast<const void*>(ball + kBallPosition), sizeof frame.ball);
  std::memcpy(frame.ball_rotation, reinterpret_cast<const void*>(ball + kBallRotation), sizeof frame.ball_rotation);
  frame.ball_shown = MatchBallShown(At<uint64_t>(kMatchSlot));
  for (int i = 0; i < pes::kMatchMen; ++i) {
    const uint64_t man = At<uint64_t>(kMenSlots + 8 * uint64_t(i));
    ReadMan(i, frame.men[i]);
    frame.men[i].present &= man && Shown(At<uint64_t>(man + kManHuman));
    ReadHands(man ? At<uint64_t>(man + kManFaceHands) : 0, i, frame.hands);
  }
  ReadScene(frame);
}

}  // namespace

uint64_t Ball() {
  const uint64_t match = At<uint64_t>(kMatchSlot), listener = match ? At<uint64_t>(match + kMatchCameraListener) : 0;
  const uint64_t world = listener ? At<uint64_t>(listener + kListenerWorld) : 0, reference = world + kWorldBall;
  if (!world || At<uint64_t>(reference) != kBallReferenceVtable) return 0;
  const uint64_t copy = At<uint64_t>(reference + kReferenceRecord);
  if (copy && At<uint64_t>(copy) != kBallVtable) Die("the ball's record is none", copy);
  return copy ? At<uint64_t>(copy + kBallData) : 0;
}

const pes::MatchFrame* SendFrame(int number, float frame_ms) {
  static pes::MatchFrame frame{.magic = pes::kMatchFrameMagic};
  if (!MatchStands()) return nullptr;
  ReadNews(number, frame_ms, frame);
  const uint64_t replay = ReplayOnScreen();
  // The replay's view is up one frame before its camera and people hold a picture; PES's wipe covers that frame. The last one stays.
  if (replay && !At<uint64_t>(At<uint64_t>(replay + kReplayMen) + kReplayManBones)) {
    frame.camera.moved = 1;
    frame.camera.kept = KeptPicture();
    Write(frame);
    return &frame;
  }
  // PES has put the match's men away before the pause's replay has a picture, and no wipe covers it here as after a goal: the last picture stays.
  if (!replay && InPauseReplay()) {
    Write(frame);
    return &frame;
  }
  if (replay) ReadReplay(replay, frame);
  else ReadPlay(frame);
  ReadBuilds(frame);
  ReadPeople(frame, frame.people);
  ReadCamera(frame.camera);
  Write(frame);
  return &frame;
}
