// pose_faults [-v] < FRAMES: men whose pose stands still, is held for a frame, goes back and forth, jumps or blinks, by what is on the screen.
// A frame the viewer covers with the last picture, or on which PES's camera cuts, cannot show a change: changes are not counted there.
// Ends with the match (`over`), so `pes_match ... --one-match | pose_faults` stops by itself. -v lists every case, without it the first few of play.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "pes/match_frame.hpp"

namespace {

constexpr float kSame_deg = 0.05f, kSame_m = 0.001f;  // a pose that does not move at all: PES's idle motions breathe
constexpr float kMoves_deg = 1, kJump_deg = 25, kTimesTheRest = 4, kBack = 0.25f;
constexpr float kSlides_m = 0.2f, kTeleport_m = 0.5f;
constexpr int kStillLeast = 3, kBlinkMost = 10;
constexpr float kRuns_m = 0.05f, kLegsSame_deg = 0.5f, kAway_m = 0.5f;  // 2.7 m a second; men_in_place's bound
constexpr int kGlidesLeast = 8;
constexpr int kHips = 8, kFirstLeg = 1, kLastLeg = 6;  // rig_names.hpp: thighs, knees, ankles
constexpr uint8_t kPlayState = 0x10, kReplayState = 0x11;

enum Context { kPlay, kReplay, kScene, kOther, kContexts };
constexpr const char* kContextName[kContexts] = {"play", "replay", "scene", "other"};
enum Fault { kStillMoving, kStillStanding, kHeld, kBackAndForth, kJump, kBlink, kTeleport, kGlides, kAway, kFaults };
constexpr const char* kFaultName[kFaults] = {"pose still while he moves", "pose still, he stands", "pose held a frame in a motion",
                                             "pose there and back", "pose jump", "gone and back", "place jumps",
                                             "legs still while he runs", "hips off his place"};
constexpr int kBuckets = 4;  // of a still stretch: under 6 frames, under half a second, under 3 s, longer
constexpr int kBucketEnd[kBuckets - 1] = {6, 27, 162};
constexpr int kShownCases = 12;

struct Step {
  float turn_deg = 0, shift_m = 0, legs_deg = 0;
  int joint = 0;
  bool Still() const { return turn_deg < kSame_deg && shift_m < kSame_m; }
};

Step Between(const pes::MatchMan& a, const pes::MatchMan& b) {
  Step step;
  for (int j = 0; j < pes::kMatchJoints; ++j) {
    float dot = 0, far = 0;
    for (int k = 0; k < 4; ++k) dot += a.rotation[j][k] * b.rotation[j][k];
    for (int k = 0; k < 3; ++k) far += (a.joint[j][k] - b.joint[j][k]) * (a.joint[j][k] - b.joint[j][k]);
    // the dot of two equal unit quaternions falls short of 1 by rounding alone
    const float turn = std::fabs(dot) > 0.9999999f ? 0 : 2 * 57.29578f * std::acos(std::min(1.0f, std::fabs(dot)));
    if (turn > step.turn_deg) step.turn_deg = turn, step.joint = j;
    if (j >= kFirstLeg && j <= kLastLeg) step.legs_deg = std::max(step.legs_deg, turn);
    step.shift_m = std::max(step.shift_m, std::sqrt(far));
  }
  return step;
}

float Apart_m(const pes::MatchMan& a, const pes::MatchMan& b) { return std::hypot(a.position[0] - b.position[0], a.position[2] - b.position[2]); }

struct Track {
  pes::MatchMan last[2];  // the frame before, and the one before that
  Step step[2];           // into last[0], into last[1]
  int frames = 0;         // in a row with this man shown
  int still = 0;
  float still_moved_m = 0;
  Context still_in = kOther;
  unsigned still_from = 0;
  int glides = 0, away = 0;
  unsigned glides_from = 0, away_from = 0;
  Context glides_in = kOther, away_in = kOther;
  float away_most_m = 0;
  int gone = -1;  // frames since he was last shown, -1: not seen yet
  uint32_t gone_id = 0;
};

struct Count {
  unsigned cases[kContexts] = {}, frames[kContexts] = {}, shown = 0;
};

Count counts[kFaults];
unsigned buckets[2][kContexts][kBuckets];
bool list_all = false;

void Case(Fault fault, Context in, unsigned frame, int place, uint32_t id, int length, float value) {
  Count& count = counts[fault];
  ++count.cases[in];
  count.frames[in] += unsigned(length);
  if (list_all || (in == kPlay && count.shown++ < kShownCases))
    std::printf("CASE %s: %s, frame %u, place %d, man %u, %d frames, %.2f\n", kFaultName[fault], kContextName[in], frame, place, id, length, double(value));
}

void EndStill(Track& t, int place) {
  if (t.still >= kStillLeast) {
    const Fault fault = t.still_moved_m > kSlides_m ? kStillMoving : kStillStanding;
    Case(fault, t.still_in, t.still_from, place, t.last[0].id, t.still, t.still_moved_m);
    int bucket = 0;
    while (bucket < kBuckets - 1 && t.still >= kBucketEnd[bucket]) ++bucket;
    ++buckets[fault][t.still_in][bucket];
  }
  t.still = 0, t.still_moved_m = 0;
  if (t.glides >= kGlidesLeast) Case(kGlides, t.glides_in, t.glides_from, place, t.last[0].id, t.glides, 0);
  if (t.away >= kStillLeast) Case(kAway, t.away_in, t.away_from, place, t.last[0].id, t.away, t.away_most_m);
  t.glides = t.away = 0, t.away_most_m = 0;
}

}  // namespace

int main(int argc, char** argv) {
  list_all = argc > 1 && !std::strcmp(argv[1], "-v");
  static pes::MatchFrame frame;
  static Track tracks[pes::kMatchMen];
  unsigned frames = 0, per_context[kContexts] = {}, man_frames[kContexts] = {};
  float clock = -1;
  float ball[3] = {};
  bool hidden_before = true;
  unsigned ball_moving_stills = 0;
  while (std::fread(&frame, sizeof frame, 1, stdin) == 1) {
    if (frame.magic != pes::kMatchFrameMagic) return std::fprintf(stderr, "another build's frames\n"), 2;
    ++frames;
    const bool clock_runs = frame.hud.period % 2 && frame.hud.clock != clock;
    clock = frame.hud.clock;
    const Context in = frame.debug.scene                                       ? kScene
                       : frame.debug.owner_state == kReplayState               ? kReplay
                       : frame.debug.owner_state == kPlayState && clock_runs ? kPlay
                                                                               : kOther;
    ++per_context[in];
    const float ball_step_m = std::hypot(frame.ball[0] - ball[0], frame.ball[2] - ball[2]);
    std::memcpy(ball, frame.ball, sizeof ball);
    const bool hidden = frame.camera.kept >= 1 || !frame.camera.moved;  // this picture shows no change from the last one
    for (int i = 0; i < pes::kMatchMen; ++i) {
      const pes::MatchMan& man = frame.men[i];
      Track& t = tracks[i];
      if (!man.present) {
        EndStill(t, i);
        if (t.frames) t.gone = 0, t.gone_id = t.last[0].id;
        if (t.gone >= 0) ++t.gone;
        t.frames = 0;
        continue;
      }
      ++man_frames[in];
      if (t.frames && man.id != t.last[0].id) EndStill(t, i), t.frames = 0;
      if (!t.frames && t.gone > 0 && t.gone <= kBlinkMost && man.id == t.gone_id && !hidden) Case(kBlink, in, frame.number, i, man.id, t.gone, 0);
      t.gone = -1;
      const Step step = t.frames ? Between(t.last[0], man) : Step{};
      if (t.frames) {
        const float moved_m = Apart_m(t.last[0], man);
        if (moved_m > kTeleport_m && !hidden) Case(kTeleport, in, frame.number, i, man.id, 1, moved_m);
        if (step.Still()) {
          if (!t.still++) t.still_in = in, t.still_from = frame.number;
          t.still_moved_m += moved_m;
          ball_moving_stills += in == kPlay && ball_step_m > 0.02f;
        } else {
          EndStill(t, i);
        }
        if (moved_m > kRuns_m && moved_m <= kTeleport_m && step.legs_deg < kLegsSame_deg) {
          if (!t.glides++) t.glides_in = in, t.glides_from = frame.number;
        } else {
          if (t.glides >= kGlidesLeast) Case(kGlides, t.glides_in, t.glides_from, i, man.id, t.glides, 0);
          t.glides = 0;
        }
        const float off_m = std::hypot(man.joint[kHips][0], man.joint[kHips][2]);
        if (off_m > kAway_m) {
          if (!t.away++) t.away_in = in, t.away_from = frame.number;
          t.away_most_m = std::max(t.away_most_m, off_m);
        } else {
          if (t.away >= kStillLeast) Case(kAway, t.away_in, t.away_from, i, man.id, t.away, t.away_most_m);
          t.away = 0, t.away_most_m = 0;
        }
      }
      if (t.frames >= 3 && !hidden && !hidden_before) {
        // judged: the step into last[0], with the one before it and the one after it
        const Step &was = t.step[0], &before = t.step[1];
        if (was.Still() && before.turn_deg > kMoves_deg && step.turn_deg > kMoves_deg) Case(kHeld, in, frame.number - 1, i, man.id, 1, step.turn_deg);
        if (was.turn_deg > kJump_deg && was.turn_deg > kTimesTheRest * std::max(step.turn_deg, before.turn_deg))
          Case(kJump, in, frame.number - 1, i, man.id, 1, was.turn_deg);
      }
      if (t.frames >= 2 && !hidden && step.turn_deg > kMoves_deg && Between(t.last[1], man).turn_deg < kBack * step.turn_deg)
        Case(kBackAndForth, in, frame.number, i, man.id, 1, step.turn_deg);
      t.last[1] = t.last[0];
      t.last[0] = man;
      t.step[1] = t.step[0];
      t.step[0] = step;
      ++t.frames;
    }
    hidden_before = hidden;
    if (frame.over) break;
  }
  for (int i = 0; i < pes::kMatchMen; ++i) EndStill(tracks[i], i);
  std::printf("%u frames", frames);
  for (int c = 0; c < kContexts; ++c) std::printf(", %s %u (%u man-frames)", kContextName[c], per_context[c], man_frames[c]);
  std::printf("%s\n", frame.over ? ", to the end of the match" : "");
  for (int f = 0; f < kFaults; ++f) {
    std::printf("%-30s", kFaultName[f]);
    for (int c = 0; c < kContexts; ++c) std::printf("  %s %u (%u)", kContextName[c], counts[f].cases[c], counts[f].frames[c]);
    std::printf("\n");
  }
  for (int f = 0; f < 2; ++f)
    for (int c = 0; c < kContexts; ++c)
      std::printf("stretches, %s, %s: under 6 frames %u, under 27 %u, under 162 %u, longer %u\n", kFaultName[f], kContextName[c], buckets[f][c][0], buckets[f][c][1],
                  buckets[f][c][2], buckets[f][c][3]);
  std::printf("still man-frames in play with the ball rolling: %u\n", ball_moving_stills);
  return frames ? 0 : 2;
}
