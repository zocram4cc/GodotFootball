// One frame of PES's own match, as apps/pes_match writes it to its standard output and PesMatch (src/gdext) reads it: what Godot draws.
// PES's axes are Godot's: x right, y up, metres.
#pragma once

#include <cstdint>

namespace pes {

inline constexpr int kMatchMen = 25;                      // 11 home, 11 away, the referee and his two assistants
inline constexpr int kMatchPlayers = 22;
inline constexpr int kMatchJoints = 20;                   // the anim skeleton's body joints, in the rig's joint order

struct MatchMan {
  uint32_t present = 0;  // PES draws him in this frame
  uint32_t id = 0;  // PES's player number (a player's team is id / 100); an official's own number
  float position[3] = {};
  float heading_rad = 0;  // 0 faces +z
  // Model space, before the heading: each joint's position, and its rotation (x, y, z, w) in PES's bone frame (pesrig::LocalPose).
  float joint[kMatchJoints][3] = {};
  float rotation[kMatchJoints][4] = {};
  // How PES builds him (docs/re/pes-re-physique.md): his whole size, and how far each bone is stretched along its own axes (x along the bone).
  // size 0: not known, the standard body.
  float size = 0;
  float stretch[kMatchJoints][3] = {};
};

// What PES's screens at a pause, at half-time and after the match say of it (match_report.hpp), out of PES's own record.
enum class Count { kShots, kShotsOnTarget, kFouls, kOffsides, kCorners, kFreeKicks, kPasses, kPassesDone, kCrosses, kInterceptions, kTackles, kSaves, kAll };
enum class MatchEventKind : uint8_t { kGoal, kCard, kChange };
struct MatchEvent {
  MatchEventKind kind{};
  uint8_t side = 0;             // whose: 0 home, 1 away
  uint8_t period = 0;           // 0 and 1 the halves, 2 and 3 extra time's
  uint8_t minute = 0, added = 0;  // as PES shows it: 45 and 2 for "45+2'"
  uint8_t own_goal = 0, red = 0;
  char name[48] = {};           // who scored, was booked or came off, UTF-8
  char other[48] = {};          // who set the goal up or came on; empty for none
};
inline constexpr int kMatchEvents = 48;
// A man's record of the match, as PES's "Individual Match Records" shows it: its rows in PES's order (0x1404DCA70), of which 11, 13 and 14 have
// fields of their own.
inline constexpr int kRecordRows = 19, kRecordMen = 17;  // PES lists at most so many of a side (0x1404EAD30)
inline constexpr int kWins = 32;                         // PES keeps the places of a side's last ball wins, so many
struct Place {
  float along = 0, across = 0;  // 0 to 1: towards the other goal, and from the left
};
inline constexpr int kAreaCells = 140;                   // the play area: 14 rows from the other goal line to his own, 10 across
struct ManRecord {
  char name[64] = {};  // as PES shows it, with the colour a team gave it
  uint16_t shirt = 0;
  uint8_t position = 0, man_of_the_match = 0, keeper = 0, minutes = 0;
  uint16_t value[kRecordRows] = {}, of[kRecordRows] = {};  // and the part in brackets, where PES has one
  float rating = 0, dribbled_m = 0, speed_kmh = 0;
  uint8_t area[kAreaCells] = {};  // 0 to 4: PES's five greens
};
struct MatchReport {
  uint8_t possession[2] = {};  // percent
  uint8_t shoot_out = 0, shoot_out_goals[2] = {};
  uint8_t events = 0;
  uint16_t count[2][int(Count::kAll)] = {};
  MatchEvent event[kMatchEvents];  // as they came
  uint8_t men[2] = {};             // of `man`, in PES's order: those who began by position, then those who came on
  ManRecord man[2][kRecordMen];
  uint8_t attack[2][3] = {};       // where a side attacked, percent: left, centre, right (0x1408C8980)
  uint8_t wins[2] = {};            // of `won`
  Place won[2][kWins] = {};        // where a side won the ball
};

inline constexpr int kPrintNameBytes = 64;   // PES keeps 61

// What PES's in-match HUD shows (docs/ports/pes-port-MatchHud.md): its own record, read after each frame. Times are in 1/60 s of play.
struct MatchHud {
  uint32_t licence = 0;  // whose scoreboard: 0 PES's own, 1 UCL, 2 England, 3 France, 4 Italy, 5 Spain, 6 Brazil, 7 and 8 EURO
  uint32_t period = 0;   // 1 and 3 the halves, 5 and 7 extra time, the even ones the breaks
  float clock = 0;       // since the period began, up to its full time
  float over = 0;        // past the period's full time, when `is_over`
  float added = 0;       // the added time the referee announced, when `added_shown`
  uint8_t is_over = 0, added_shown = 0, long_extra_time = 0;
  uint8_t score_shown = 0, radar_shown = 0;
  uint8_t score[2] = {}, cards[2] = {};
  uint8_t team_colour[2][2][3] = {};  // home, away; the kit's first and second colour; r g b
  uint8_t plate_team[2] = {0, 1};     // whose man the left and the right plate show: PES exchanges them with the ends (0x1420BD980)
  uint8_t plate_shown[2] = {}, plate_card[2] = {};  // from here on by team, home and away
  uint8_t attack_level[2] = {}, tactics[2] = {};  // 0 to 4; a bit for each of the four tactics that is on, in the order up, down, left, right
  uint8_t stamina[2] = {}, stamina_colour[2][4] = {};  // the man in control's, in percent; r g b a
  uint8_t tag_shown[2] = {};          // his name over his head
  float tag_place[2][2] = {};         // its middle, on PES's stage of 1920 x 1080
  int32_t plate_number[2] = {};       // the man in control on each side: his shirt number, -1 for none
  float radar_colour[2][4] = {};
  char plate_name[2][kPrintNameBytes] = {};  // UTF-8, with PES's colour tags
  // PES's triangles over the men in control (model2D::ModelCursor), those that are up: its middle on the stage, r g b a.
  uint32_t markers = 0;
  float marker_place[2][2] = {};
  uint8_t marker_colour[2][4] = {};
  char team_name[2][16] = {};         // the scoreboard's short names
};

// How PES dresses the men (docs/ports/pes-port-MatchPeople.md).
inline constexpr int kUniformSlots = 4;      // home, home keeper, away, away keeper
inline constexpr int kLookBytes = 72;        // PES's appearance record (pes::AppearanceRecord)
struct MatchPeople {
  uint32_t kit[kUniformSlots] = {};          // PES's kit ids: team << 14 | keeper << 7 | index
  char official_kit[128] = {};               // the officials' kit config, a VFS path
  uint32_t number[kMatchPlayers] = {};       // shirt number
  char name[kMatchPlayers][kPrintNameBytes] = {};  // print name, UTF-8
  uint8_t look[kMatchPlayers][kLookBytes] = {};
  // What the fans' banners are made of (docs/re/pes-re-pitch-people.md 5); home, away.
  uint32_t team[2] = {};                      // the team's number
  uint8_t banner_colour[2][2][3] = {};        // the team record's two colours, r g b
  uint32_t banner_slogans[2] = {};            // which slogan set, b_txt_*NN
};

// Which parts of the stadium PES leaves out for its camera (0x141E9D2F0): the near stands and every upper tier in play, and what stands in a scene's
// way. A bit for each side of the pitch as fox2's "direction" numbers them: 0 main, 1 back, 2 left, 3 right, 4 the middle.
struct MatchStands {
  uint32_t tier[3] = {};    // lower, middle, upper; the crowd on them too
  uint32_t board_face = 0, board_back = 0;  // the hoardings round the pitch
  uint32_t in_scenes = 0;   // 1: the parts made for scenes are drawn, 0: the ones made for play
  uint32_t no_shadow = 0;   // 1: what is left out throws no shadow either
};

// The camera PES draws this frame through, whichever of its cameras that is: in play, kick-off, a scene's, the replay's.
struct MatchCamera {
  float eye[3] = {};
  float target[3] = {};
  float up[3] = {};
  float fov_rad = 0;  // the picture's height at 16:9; 0: PES has no camera
  float near_m = 0, far_m = 0;
  uint32_t moved = 0;  // 1: it moved here from the last frame's place; 0: a cut
  float kept = 0;      // how much the picture PES keeps from before a change of scene covers this one: 1 wholly, 0 not
  MatchStands stands;
  uint32_t scene_exposure = 0;  // 1: PES meters the light with the rig's limits for scenes; 0: with those for play
};

// The men's hands as PES's renderer gets them (docs/ports/pes-port-MatchCamera.md 8): each finger joint's rotation (x, y, z, w) against the
// hand, in PES's bone frames, thumb to ring finger in the hand skeleton's order. Both hands are left ones: the right is its mirror image.
inline constexpr int kFingerJoints = 19;
struct MatchHands {
  uint32_t known[kMatchMen] = {};
  float finger[kMatchMen][2][kFingerJoints][4] = {};  // left, right
};

// For the debug overlay (apps/pes_match_debug.cpp): what PES is doing, and how the program that runs it fares.
// PES's popup screens (match card, line-up, goal, title, big score, card, injury, substitution, statistics, message), as PES plays and fills
// their movies (docs/ports/pes-port-MatchHud.md 7 and 8): the screens that are up, the labels played in them and what stands in their clips.
// The line-up (0x1420D9A90) is the largest: 52 texts and pictures (11 men with number, name and picture, 12 substitutes, 7 of the team),
// and up to two labels for each of its men.
inline constexpr int kPopupScreens = 4, kPopupLabels = 48, kPopupFields = 64;
struct PopupLabel {
  uint32_t frame = 0;     // the logic frame PES played it in
  char in[24] = {};       // only inside the clip of this name; empty: the whole movie
  char label[36] = {};
};
struct PopupScreen {
  char movie[32] = {};
  uint32_t labels = 0;
  PopupLabel label[kPopupLabels];  // each once, the last played last
};
struct PopupField {
  enum Kind : uint8_t { kText, kPicture, kFile };
  uint8_t screen = 0, kind = kText;
  uint8_t font = 0, align = 0;  // PES's font number (0 pes_fnt, 21 matchBold_fnt); 0 left, 1 centre, 2 right
  float scale = 1;
  uint8_t colour[4] = {255, 255, 255, 255};  // r g b a
  char in[24] = {}, name[32] = {};  // the clip, and the repeated clip it lies in ("" for none)
  char text[64] = {};               // UTF-8, or a crest's name in common/render/symbol/flag, or a picture's path in common/render
};
struct MatchPopups {
  int32_t screens = 0, fields = 0;
  PopupScreen screen[kPopupScreens];
  PopupField field[kPopupFields];
};

// What a side's coach decides on (docs/ports/pes-port-CoachMode.md 9): all PES's Game Plan shows and changes. A man is named by his place in
// MatchCoach::man; kNobody where there is none.
inline constexpr int kSquadMen = 23, kOnPitch = 11, kInstructions = 4, kChangesWaiting = 6, kPlanPresets = 3, kPlanPhases = 3, kPositions = 13, kTakers = 6,
                     kJoiners = 3, kFigureCorners = 6, kDuties = kTakers + 1,
                     kAbilities = 29, kSkills = 41, kComStyles = 7;
inline constexpr uint8_t kNobody = 0xFF, kNotKnown = 0xFF;
// PES's four pages "Player Details"; its text numbers for all of it: section 9 of the document.
struct CoachDetails {
  uint64_t skills = 0;          // a bit each, from the lowest, in the order of the page
  uint16_t style_fits = 0;      // a bit a position: there his playing style shows
  uint8_t com_styles = 0;       // a bit each
  uint8_t playing_style = 0;    // 0 none, to 21
  uint8_t age = 0, height_cm = 0, weight_kg = 0, left_footed = 0;
  uint8_t inspire[3] = {};      // stars, 0 to 2: dribbling through, low pass, lofted pass
  uint8_t ability[kAbilities] = {};  // as the page shows them: seventeen of its page 2, twelve of page 3
};
struct CoachMan {
  uint32_t id = 0;                    // PES's player number
  uint16_t shirt = 0;                 // up to 999: some teams of this install have such numbers
  uint8_t position = 0;               // PES's 0 to 12, GK to CF; of the first eleven only
  uint8_t stamina = 0, may_play = 0;  // percent; 0: not from the bench any more
  char name[39] = {};                 // as PES's HUD has it, UTF-8
  uint8_t own_position = kNotKnown;   // what he is in the database, 0 to 12: the bench shows it
  uint8_t condition = kNotKnown;      // the arrow, 0 (down) to 4 (up)
  uint8_t rating[kPositions] = {};    // PES's overall rating of him at each position
  uint8_t aptitude[kPositions] = {};  // how well he knows each: 0 not, 1 half, 2 well
  uint8_t figure[kFigureCorners] = {};  // the hexagon, to 100: in the order of PES's own list (0x141513120)
  uint8_t duty[kDuties] = {};           // PES's rating of him as a taker of each kind (MatchCoach::taker), last as one who joins the attack
  uint8_t yellow = 0, red = 0, hurt = 0;
  uint8_t came_on = 0, went_off = 0;  // in a change of this match
  CoachDetails details;
};
struct CoachFormation {  // by place, 0 the keeper
  uint8_t position[kOnPitch] = {};
  uint8_t depth[kOnPitch] = {}, width[kOnPitch] = {};  // 0 to 52 from the own goal line to the middle; 0 (left) to 104
};
struct CoachPreset {
  CoachFormation phase[kPlanPhases];  // at kick-off, with the ball, without it
  uint8_t fluid = 0;                  // 0: the kick-off's formation holds in all three
  uint8_t mark[kOnPitch] = {};        // the place of the opponent the man in this place marks, 0 to 10 of the other side, or kNobody
  uint8_t slider[5] = {}, style[7] = {};
  uint8_t instruction[kInstructions] = {}, instruction_on[kInstructions] = {};  // PES's number of each, 0 none
  uint8_t instruction_man[kInstructions] = {};                                  // whom it is about (number 14: of the other side), or kNobody
};
struct MatchCoach {
  uint8_t men = 0;           // in PES's order: the places on the pitch, then the bench
  uint8_t changes_left = 0;
  uint8_t plan = 0;          // which preset tactics are in use, from 0
  uint8_t waiting = 0;       // changes that wait for the next stoppage
  uint8_t off[kChangesWaiting] = {}, on[kChangesWaiting] = {};  // their places in `man`
  uint8_t instruction[kInstructions] = {};                      // of the preset in use, as the three below: the same is in preset[plan]
  uint8_t instruction_on[kInstructions] = {};
  uint8_t slider[5] = {}, style[7] = {};
  CoachMan man[kSquadMen];
  CoachPreset preset[kPlanPresets];
  uint8_t place_of[kOnPitch] = {};  // of each man on the pitch his place in a formation, 0 to 10: the row of PES's formations that is his
  CoachFormation standard[kPlanPhases];  // what PES's list of formations calls "Default" (order "formation 0"), by place
  uint8_t captain = kNobody;
  uint8_t taker[kTakers] = {kNobody, kNobody, kNobody, kNobody, kNobody, kNobody};  // the kinds: section 9 of the document
  uint8_t joiner[kJoiners] = {kNobody, kNobody, kNobody};                           // who joins the attack at a set piece
  uint8_t auto_changes = 0;                                                         // substitutions by the computer, 0 (off) to 3
  uint8_t auto_level = 0, auto_preset = 0, auto_trap = 0;                           // attack level, preset tactics, offside trap by the computer
  uint8_t pad_preset = 0;                                                           // PES's "Switch Preset Tactics"
  uint8_t lineup = 0;  // before a match, PES's "Auto Lineup Select": 0 unedited, 1 by ability, 2 no preference, 3 by form
  uint8_t changes_allowed = 0, changes_used = 0;
  uint8_t freehand = 0;  // 1: the setting freehand: any position at any place
};

inline constexpr uint8_t kOwnerPlays = 0x10;
inline constexpr uint8_t kOwnerReplays = 0x11;  // a goal, or the highlights of a break
struct MatchDebug {
  uint8_t owner_state = 0, owner_step = 0;                      // PES's match owner: 0x10 play, 0x11 replay
  uint8_t replay = 0, replay_state = 0, replay_angle = 0;       // replay: there is one; the angles from 0
  uint8_t scene = 0;                                            // a cut's scene is there, the match's or the replay's
  uint32_t scene_step = 0;                                      // 2 loading, 4 ready, 6 playing
  uint32_t waiting = 0;                                         // files PES asked for and has not got
  float frame_ms = 0;
  char scene_file[64] = {}, waiting_file[96] = {}, lacking_file[96] = {};
  char commit[16] = {};
};

// A rigid object of the scene PES plays (MatchObjects): the players' tunnel, staff that stands still.
inline constexpr int kMatchObjects = 24;
struct MatchObject {
  char model[128] = {};  // PES's path of its .fpk, without the platform's folder
  float position[3] = {};
  float rotation[4] = {};  // x, y, z, w
};
// What a scene's Env record switches, in DemoPlayEnvData's order: a bit of MatchObjects::hidden each.
enum MatchShown : uint32_t {
  kShownStadium = 0,      // off: the scene has a set of its own (the tunnel), and PES does not draw the stadium with its pitch
  kShownCheer = 6,        // the fans' banners
  kShownCrane = 7,        // the camera cranes left and right
  kShownStands = 9,       // by side: main, back, left, right
  kShownCameramen = 13,   // by side
  kShownOthers = 17,      // stewards, ball boys, walkers, by side
  kShownCoaches = 21,
  kShownBench = 22,
  kShownEntranceRoute = 23,
  kShownFlags = 26,
};

// The record packs them (PES's own writer, 0x141F64D70): from its byte +0x82 the stadium, the boards of the four sides as bits,
// the corner flags, the banners, the cranes (4 left, 8 right), then stands, cameramen and others as a bit a side each, and one
// byte each for the coaches, the bench, the way in, the scene's parts and the background's.
inline constexpr int kShownBytes = 13;
inline uint32_t SceneHidden(const uint8_t (&record)[kShownBytes]) {
  // A flag each: its byte and the bit in it, 0 for the whole byte.
  constexpr struct { uint8_t byte, bit; } kAt[kShownFlags] = {
      {0, 0}, {1, 1}, {1, 2}, {1, 4}, {1, 8}, {2, 0}, {3, 0}, {4, 4}, {4, 8}, {5, 1}, {5, 2}, {5, 4}, {5, 8},
      {6, 1}, {6, 2}, {6, 4}, {6, 8}, {7, 1}, {7, 2}, {7, 4}, {7, 8}, {8, 0}, {9, 0}, {10, 0}, {11, 0}, {12, 0}};
  uint32_t hidden = 0;
  for (uint32_t flag = 0; flag < kShownFlags; ++flag)
    if (!(record[kAt[flag].byte] & (kAt[flag].bit ? kAt[flag].bit : 0xFF))) hidden |= 1u << flag;
  return hidden;
}
// A ball of the scene's own, which PES draws with a draw::Ball the scene's object has beside the match's: in a scorer's hands, on the spot,
// at a kicker's foot (FixDemoObject's update, 0x141F828F0). Only those PES shows are told.
struct SceneBall {
  uint32_t slot = 0;  // its number in the cut
  float position[3] = {};
  float rotation[4] = {};  // x, y, z, w
};
// The most balls one cut holds (goal_s_pickupball02, pk_00_intro_c1_s_common). Their display times take turns.
inline constexpr int kSceneBalls = 2;
struct MatchObjects {
  uint32_t hidden = 0;  // a bit per MatchShown flag the scene switches off
  uint32_t count = 0;
  uint32_t balls = 0;
  MatchObject object[kMatchObjects];
  SceneBall ball[kSceneBalls];
};

// What a scene moves by a skeleton: the cup, flags, the press and its cameras, people. The fullest of PES's 4,925 cuts
// (ent_011_st074_cmn_mob.fdc) has 59 of them with 1,003 joints.
inline constexpr int kMovedObjects = 64, kMovedJoints = 1024;
struct MovedObject {
  char model[128] = {};     // as MatchObject's
  char skeleton[128] = {};  // PES's path of the .ask its joints follow
  uint32_t slot = 0;        // its number in the cut
  uint32_t first = 0, joints = 0;  // its joints in the arrays below
  float position[3] = {};
  float rotation[4] = {};  // x, y, z, w
};
struct MatchMoved {
  uint32_t count = 0, joints = 0;
  MovedObject object[kMovedObjects];
  float joint[kMovedJoints][3] = {};     // model space
  float rotation[kMovedJoints][4] = {};  // model space; x, y, z, w
};

// The goal nets as PES's cloth has them, the goal at -x first: where each point is now, and which point each corner of the net's model follows.
constexpr int kMatchNets = 2, kNetPoints = 633, kNetCorners = 3546;
struct MatchNets {
  uint32_t known = 0;
  float points[kMatchNets][kNetPoints][3] = {};
  uint16_t follows[kMatchNets][kNetCorners] = {};
};

// Cut files PES has opened since the last frame: it does so seconds before a scene shows what they name.
struct MatchCuts {
  static constexpr int kMost = 8, kLength = 96;
  uint32_t count = 0;
  char file[kMost][kLength] = {};
};

// What PES's own sound did since the last frame (apps/pes_match_sound.hpp), and the cue sheets it has open.
struct MatchCue {
  enum Kind : uint32_t { kStart, kStop, kVolume, kControl };
  static constexpr int kName = 48, kLabels = 4, kLabel = 24;
  uint64_t handle = 0;  // PES's, of one running sound
  float value = 0;      // kVolume: linear; kControl: the AISAC control's, 0 to 1
  int32_t ms = 0;       // the way there; kStart: the fade in; kStop: the fade out, 0 the cue's own release, -1 none at all
  Kind kind = kStart;
  char name[kName] = {};            // kStart: the cue; kControl: the control
  char label[kLabels][kLabel] = {};  // kStart: the selector labels that hold for it ("Normal", "Country_231")
};
struct MatchCues {
  static constexpr int kMost = 32, kBanks = 64;
  uint32_t count = 0, banks = 0;
  MatchCue cue[kMost];
  char bank[kBanks][MatchCue::kName] = {};  // "SE_Movement" for SE_Movement.acb; PES looks a cue up in this order
};

// What PES has last told the stadium's screens (0x141EAD690, 0x141EAD610): what each of its four screen pictures shows, TV_BOX00, TV_BOX01, TV_LINE00 and
// TV_LINE01, and the score they write. PES tells nothing to the second of each pair (0x1419B0B8A): those stay off.
struct MatchScreens {
  static constexpr int kScreens = 4;
  // PES's numbers: off, the live picture, and the pictures put together by the names of the stadium's tv template.
  enum Mode : uint8_t { kOff, kLive, kMatchLarge, kMatchScoreLarge, kScoreLarge, kMatchSmall, kMatchScoreSmall, kScoreSmall };
  Mode mode[kScreens] = {};
  uint8_t goals[2] = {};  // home, away; PES shows no more than 99 (0x1419ECBA0)
};

struct MatchFrame {
  uint32_t magic = 0;   // kMatchFrameMagic
  uint32_t number = 0;  // from 1
  float ball[3] = {};  // the match's ball
  uint32_t ball_shown = 0;  // 1: PES draws it (its draw::Ball's switch); a scene with a ball of its own may have it off
  MatchMan men[kMatchMen];
  MatchHud hud;
  MatchPeople people;
  MatchCamera camera;
  MatchHands hands;
  MatchPopups popups;
  MatchCoach coach[2];  // home, away
  MatchReport report;
  MatchObjects objects;
  MatchMoved moved;
  MatchDebug debug;
  uint32_t stadium = 0;  // where PES plays the match: its scenes' cameras stand on this stadium's stands
  uint32_t night = 0, weather = 0, season = 0;  // 1: by floodlight; 0 fine, 1 rain, 2 snow; 0 summer, 1 winter
  uint32_t at_break = 0;  // 1: a period is over, and PES's menu waits for the order "continue"
  uint32_t over = 0;     // 1: the match and its replays are over, and PES waits in its menu after a match to be left (the order "leave")
  uint32_t ball_id = 0;  // the ball's number in Ball.bin; 0xFFFF: no match has one yet
  float ball_rotation[4] = {0, 0, 0, 1};  // x, y, z, w: how PES draws the ball turned (0x141EBE030's third argument)
  MatchNets nets;
  MatchCuts cuts;
  MatchCues cues;
  // What the referee holds, a bit each: yellow and red card, yellow and red note, pen, whistle in his mouth, whistle in his hand.
  uint32_t referee_props = 0;
  MatchScreens screens;
};
// "PMF3" and the frame's size: a program and an extension built from different headers do not understand each other.
inline constexpr uint32_t kMatchFrameMagic = 0x33464D50 ^ uint32_t(sizeof(MatchFrame));

}  // namespace pes
