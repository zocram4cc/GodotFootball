#pragma once

#include <array>
#include <utility>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>

#include "os/child.hpp"
#include "gdext/pes_library.hpp"
#include "pes/match_frame.hpp"
#include "rig/joint_pose.hpp"

namespace godot {

// PES's own match (apps/pes_match, a process of its own): each step takes one finished logic frame, and the drawing asks for the men and the
// ball between the last two (alpha 0: the previous one, 1: the last). Fox space is Godot's: y up, metres.
class PesMatch : public RefCounted {
  GDCLASS(PesMatch, RefCounted)

 public:

  // program: apps/pes_match; state: the directory the match starts from; image: PES's unpacked image. Does not wait for the first frame:
  // PES may load for seconds. Until it comes, frame_number() is 0 and nobody is there.
  Error start(const Ref<PesLibrary>& library, const String& program, const String& state, const String& image, const PackedStringArray& options);  // options: pes_match's own
  // The next logic frame (1/54 s of play). ERR_FILE_EOF when the match has ended; its program has said why on the standard error output.
  Error step();
  int frame_number() const { return int(now_.number); }

  int man_count() const { return pes::kMatchMen; }  // 11 home, 11 away, the referee, his assistants
  bool man_present(int index) const;
  int referee_props() const { return int(now_.referee_props); }
  int man_id(int index) const;  // PES's player number; it changes when another man takes the place
  Vector3 man_position(int index, double alpha) const;
  double man_heading(int index, double alpha) const;  // radians about y, 0 faces +z
  void pose(int index, Skeleton3D* skeleton, double alpha) const;
  // Rests the fingers in PES's default hand pose. ponytail: PES's match plays a hand sequence per clip (PesAnimation::ApplyHands does for a known
  // clip); the frame does not carry the clip yet.
  void rest_hands(Skeleton3D* skeleton, bool holds_flag = false) const;
  // PES's dress of a man: his uniform slot's kit (0 = 1st, team in man_id), whether that is a keeper's, his shirt number and name,
  // and his appearance record for PesLibrary.set_appearance. The officials share one kit config (a VFS path).
  int man_kit(int index) const;
  bool man_keeper(int index) const;
  bool man_captain(int index) const;  // PES's sheet names him: he wears the armband
  int man_number(int index) const;
  int ball_id() const { return now_.ball_id == 0xFFFF ? -1 : int(now_.ball_id); }  // PES's number of the match's ball; -1: none yet
  int night() const { return int(now_.night); }      // 1: by floodlight
  int weather() const { return int(now_.weather); }  // 0 fine, 1 rain, 2 snow
  bool at_break() const { return now_.at_break != 0; }  // half-time and the like; it waits for the order "continue"
  bool over() const { return now_.over != 0; }       // the match and its replays; it waits for the order "leave" or "match"
  int season() const { return int(now_.season); }    // 0 summer, 1 winter
  int stadium() const { return int(now_.stadium); }  // PES's number of the stadium the match is played in
  String man_name(int index) const;
  PackedByteArray man_look(int index) const;
  String official_kit() const { return String::utf8(now_.people.official_kit); }
  // What the fans' banners are made of; home, away (the colours: each team's first and second).
  PackedInt32Array banner_teams() const { return {int32_t(now_.people.team[0]), int32_t(now_.people.team[1])}; }
  PackedInt32Array banner_slogans() const { return {int32_t(now_.people.banner_slogans[0]), int32_t(now_.people.banner_slogans[1])}; }
  PackedColorArray banner_colours() const;
  Vector3 ball_position(double alpha) const;  // the match's ball
  Quaternion ball_rotation(double alpha) const;
  bool ball_shown() const { return now_.ball_shown != 0; }  // PES draws the match's ball
  Array scene_balls(double alpha) const;  // of Transform3D: the balls of the scene's own that PES shows
  std::vector<pes::MatchCue> take_cues() { return std::exchange(soundCues_, {}); }  // what PES's sound did since this was last asked
  PackedStringArray take_opened_cuts() { return std::exchange(cuts_, {}); }  // PES's cut files, opened since this was last asked
  void shape_net(const Ref<ArrayMesh>& mesh, int net, double alpha);  // the net's cloth as PES has it; the goal at -x is 0
  bool ball_known() const;  // false until PES's record of the ball is filled: a match being loaded, the walk-out before it
  Dictionary hud() const;  // what PES's HUD shows after this frame (pes::MatchHud), the clock as its scoreboard's time
  // Where the name over the man in control stands, as parts of the picture; side 0 home, 1 away. Only when hud() says it is shown.
  Vector2 tag_place(int side, double alpha) const;
  // PES's triangles over the men in control: one a colour; its middle on the 1920 x 1080 stage.
  Vector2 marker_place(int marker, double alpha) const;
  PackedColorArray marker_colours() const;
  Array popups() const;    // pes::MatchPopups: a dictionary for each screen that is up
  // An order of a side's coach (apps/pes_match_coach.hpp says which there are), for the next frame the program runs: some frames after the shown one.
  void order(const String& text);
  bool frame_waits();  // takes in what the program has written; true when step() would not wait: a whole frame is here, or the program has gone
  // pes::MatchCoach of both sides, its fields by their names there: "men" (by place), "presets" (each with its "phases"), "captain", "takers" and so on.
  // A condition or own position PES's memory did not give is -1, a rating 0, a place that names nobody 255.
  Array coach() const;
  // The same of two teams before their match: from a run of the program, which writes pes::MatchCoach[2]. Empty when it fails.
  static Array plans(const String& program, const PackedStringArray& arguments);
  // pes::MatchReport: "possession" (home, away), "counts" (home, away: a number for each pes::Count), "shoot_out" (goals home and away; empty without
  // one), "events" (kind 0 goal, 1 card, 2 change; side, period, minute, added, own_goal, red, name, other).
  Dictionary report() const;
  Array records() const;  // each side's men with their match records, in PES's order
  Dictionary debug() const;  // pes::MatchDebug, for the debug overlay
  // PES's own camera: place, direction, field of view, near and far. Before a cut there is no way between: the camera stands behind it at once.
  void place_camera(Camera3D* camera, double alpha) const;
  // How much the picture PES keeps from before a change of scene covers this one: 1 wholly, 0 not.
  double kept_picture() const { return now_.camera.kept; }
  bool stadium_shown() const { return !(now_.objects.hidden & 1u << pes::kShownStadium); }
  // Which parts of the stadium PES draws now, to compare with the last picture's; and whether one is among them: `stand` is its fox2 kind and direction.
  PackedInt32Array stands() const;
  Dictionary screens() const;  // what PES has told the stadium's screens: "modes" (pes::MatchScreens), "goals" home and away
  bool stand_shown(Vector2i stand) const;
  bool hidden_stands_cast() const { return !now_.camera.stands.no_shadow; }
  bool scene_exposure() const { return now_.camera.scene_exposure; }
  bool play_camera() const { return now_.debug.owner_state == pes::kOwnerPlays && !now_.debug.scene; }  // the match's own camera, no scene's or replay's
  bool replays() const { return now_.debug.owner_state == pes::kOwnerReplays; }  // a goal's replay, or the highlights
  int64_t scene_hidden() const { return now_.objects.hidden; }  // a bit per pes::MatchShown flag
  Array moved_objects(double alpha) const;  // of {model, skeleton, transform}: those a skeleton moves
  void pose_scene_object(int index, Skeleton3D* skeleton, double alpha) const;  // the bones of moved_objects()[index]
  Array scene_objects(double alpha) const;  // of {model: PES's path, transform}: the rigid objects of the scene PES plays
  // The side (0 home, 1 away) that PES's referee gave a goal on this logic frame, else -1.
  const pes::MatchFrame& frame() const { return now_; }  // for the native readers of the frame (PesAudio)

 protected:
  static void _bind_methods();

 private:
  using Poses = std::array<pesrig::LocalPose, pes::kMatchMen>;
  bool Known(int index) const { return index >= 0 && index < pes::kMatchMen; }
  // False across a jump (a restart, another man in the place): the drawing then shows the last frame, not a slide between the two.
  bool Continuous(int index) const;
  bool BallContinuous() const;
  const pes::MovedObject* MovedBefore(const pes::MovedObject& o) const;  // the same object in the frame before, or null
  bool TakeFrame(bool wait);

  Ref<PesLibrary> library_;  // keeps the rig alive
  os::Child program_;  // its output is the frames, its input the orders
  pes::MatchFrame before_, now_;
  pes::MatchFrame next_;  // the one coming in; its first got_ bytes are here
  size_t got_ = 0;
  PackedStringArray cuts_;
  std::vector<pes::MatchCue> soundCues_;
  uint64_t net_still_[pes::kMatchNets] = {};  // the mesh that has the places the net came to rest in
  Poses posesBefore_, posesNow_;
  struct Built {  // whose build a character has
    uint64_t skeleton = 0;
    float size = 0;
    float stretch[pes::kMatchJoints][3] = {};
  };
  mutable std::array<Built, pes::kMatchMen> built_;
  void GiveBuild(int index, Skeleton3D* skeleton) const;
  using Fingers = std::array<std::array<std::array<pesrig::Quat, pes::kFingerJoints>, 2>, pes::kMatchMen>;  // man, left and right, joint
  Fingers fingersBefore_, fingersNow_;
};

}  // namespace godot
