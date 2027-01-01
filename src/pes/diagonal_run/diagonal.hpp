// The diagonal run (action 0x21): who may start one, where to, what it is worth and when it stops. No address of PES's here: Match is every
// question the rules put to the match, and each is asked in PES's order.
#pragma once
#include <cstddef>
#include <cstdint>

#include "../vectors.hpp"

namespace pes::diagonal_run {

// What the run's object holds between its calls.
struct Runners {
  uint8_t unknown_000[0xE5];
  uint8_t found_by[11];  // by a man's number in the team: which search found him (numbers.hpp)
  uint8_t unknown_0F0[0x288 - 0xF0];
  uint32_t found;        // the men the searches of this round picked, a bit each
  uint8_t search;        // the search that picked last
  uint8_t unknown_28D[3];
  Vec3 to;               // the point the first search noted
};
static_assert(offsetof(Runners, found_by) == 0xE5 && offsetof(Runners, found) == 0x288 && offsetof(Runners, to) == 0x290);

// The tactics table's row of the run (selected by the match's registry), by what the rules read of it.
struct Weights {
  uint8_t unknown_00[0x14];
  float turn_full, turn_none;       // how far beyond the ball's z he must be for the turn: all of it, none of it
  float unknown_1C, unknown_20;
  float ball_behind, ball_behind_ahead;  // how far he may be ahead of the ball; with the man ahead of it (OPEN)
  float unknown_2C;
  float depth_least;                // how far behind the other side's line he must be
  float cone, unknown_38, unknown_3C;
  float cone_called;                // the cone of a man already called for
  float reach, reach_called;        // how far from the ball's place to be he may be
  float nearest;                    // and no nearer than this
  float apex_short;                 // the cone starts this far short of the ball's place
  float no_slower;                  // of the man on the ball
};
static_assert(offsetof(Weights, turn_full) == 0x14 && offsetof(Weights, ball_behind) == 0x24 && offsetof(Weights, depth_least) == 0x30 &&
              offsetof(Weights, cone_called) == 0x40 && offsetof(Weights, no_slower) == 0x54);

struct Pitch {
  float unknown_00, half_width, unknown_08, unknown_0C, unknown_10, unknown_14, box_depth_x, box_half_width, half_length;
};
static_assert(offsetof(Pitch, half_width) == 4 && offsetof(Pitch, box_depth_x) == 0x18 && offsetof(Pitch, half_length) == 0x20);

// The functions of PES's that are these rules. Match keeps PES's stack through them.
enum class Rule {
  kStops, kChoose, kWorth, kAlreadyThere, kCanBeServed, kInside, kCross, kHolder, kFirstSearch, kSecondSearch, kCrowded, kSeen, kOpen,
  kLeaveSecondLine, kSide, kByTheBall, kWhereTo, kOver
};

class Match {
 public:
  virtual void Enter(Rule rule) = 0;
  virtual void Leave(Rule rule) = 0;

  // The match, its rules and pitch.
  virtual bool SwitchedOn(int which) = 0;
  virtual int PlayingRules() = 0;
  virtual bool OnThePitch(uint32_t man) = 0;
  virtual const Pitch& ThePitch() = 0;
  virtual float FramesPerSecond() = 0;
  virtual float Speed(float kmh) = 0;         // in the match's unit
  virtual float Pace(float kmh) = 0;          // as the ball-event code converts (another of PES's)
  virtual float Root(float squared) = 0;

  // The team that is asked about, as the manager handed it, and the team blocks by side.
  virtual int Side() = 0;
  virtual uint32_t Reference() = 0;           // the man on the ball, or whom the team plays around
  virtual uint32_t StateNow(int slot) = 0;
  virtual int RoleNow(int slot) = 0;          // of the team handed over
  virtual uint32_t OtherMan() = 0;            // the team's man +0x4B40 (OPEN)
  virtual bool HeldBack(int slot) = 0;        // +0x8C1F (OPEN), of a man passing
  virtual bool Flag255(int side) = 0;         // OPEN, no run without it
  virtual bool EverybodyWide(int side) = 0;   // +0xB6E0 (OPEN)
  virtual float Forward_deg(int side) = 0;    // +0x250
  virtual uint8_t Direction(int side) = 0;    // +0x254, +1 or 0xFF
  virtual float HandedForward_deg() = 0;      // the same two, of the team handed over
  virtual uint8_t HandedDirection() = 0;
  virtual uint8_t GivenDirection() = 0;        // and the direction of the team block a search is given
  virtual uint32_t GivenState(int slot) = 0;
  virtual int Role(int side, int slot) = 0;
  virtual uint32_t Concept(int side, int slot) = 0;
  virtual uint8_t NoteKind(int side, int slot) = 0;  // +0x288, by 64 bytes
  virtual Vec3 PlaceOf(int side, int slot) = 0;      // +0x48F4, by 12 bytes
  virtual uint32_t TeamsMan(int side) = 0;           // +0x78
  virtual uint32_t FramesInAction(int side, int slot) = 0;

  // Men.
  virtual uint32_t ManWithBall() = 0;
  virtual bool SideHasBall(int side) = 0;     // 0x140A50250
  virtual int SideHasBallValue(int side) = 0;
  virtual uint32_t AskedHolder(int side) = 0;  // 0x140A63020
  virtual void AskOfSide(int side) = 0;        // 0x140599D90, answer unused
  virtual int Mate(int side) = 0;              // 0x1405969B0
  virtual uint32_t AnalysisHolder() = 0;
  virtual Vec3 Body(uint32_t man) = 0;
  virtual float Facing_deg(uint32_t man) = 0;
  virtual uint32_t Body5D8(uint32_t man) = 0;  // OPEN
  virtual uint8_t Position(uint32_t man) = 0;  // of the man's record, byte 1
  virtual bool RecordBit(uint32_t man, int bit) = 0;  // of the record's word +8 (64 bits from there)
  virtual bool PositionLeftAlone(uint8_t position) = 0;  // 0x140A6E340
  virtual int Grade(uint32_t man) = 0;         // 0x140A58320
  virtual int PlayingPosition(uint32_t man) = 0;  // 0x140A580A0
  virtual uint8_t Foot(uint32_t man) = 0;      // 0x14124DAD0, +0x34
  virtual uint8_t TeamState() = 0;             // 0x140A4F230
  virtual bool SpecialData(uint32_t man) = 0;  // 0x14050F560
  virtual bool Barred(uint32_t man) = 0;       // 0x140A53460
  virtual int Running(uint32_t man) = 0;       // 0x140A6E6B0
  virtual float Room(uint32_t man) = 0;        // 0x140A760E0 from where he stands
  virtual float MovingTo_deg(uint32_t man, float seconds_per_frame) = 0;  // 0x140458740
  virtual Vec3 VelocityAhead(uint32_t man) = 0;   // 0x140A6C6D0
  virtual float BearingToTarget_deg(uint32_t man) = 0;  // from where he stands to where he is going
  virtual float TargetZ(uint32_t man) = 0;              // 0x140A76240: the point he is going to
  virtual float BearingFrom_deg(uint32_t from, const Vec3& to) = 0;
  virtual float BearingBetween_deg(uint32_t from, uint32_t to) = 0;  // 0x140439FE0
  virtual float Turn_deg(float from, float to) = 0;  // 0x14043A0A0
  virtual float Arctangent(float y, float x) = 0;    // 0x140A92D40
  virtual bool Beyond(uint32_t man, float margin) = 0;  // 0x140A4C9A0 (offside by the margin)
  virtual bool Ahead(float of, float than, uint8_t direction, float margin) = 0;  // 0x140A4C720
  virtual uint32_t FramesSince(uint32_t man, uint32_t action) = 0;  // 0x140A4E120
  virtual bool Busy(uint32_t man) = 0;         // 0x1405A7FE0
  virtual bool MayTake(uint32_t state, uint32_t man) = 0;  // 0x140A40000
  virtual int Freedom(uint32_t state) = 0;     // 0x140A40050
  virtual bool Called(uint32_t man) = 0;       // 0x1405A4830, without and with its third question
  virtual bool CalledAtAll(uint32_t man) = 0;
  virtual bool Flagged(int slot) = 0;          // the analysis' +0x24D38, +0x24D44
  virtual bool Flag593(uint32_t man) = 0;      // 0x140593BD0
  virtual uint32_t Marker(uint32_t man) = 0;   // 0x140A62850
  virtual bool FirstFits(uint32_t man) = 0;    // 0x140615770, translated
  virtual bool SecondFits(uint32_t man) = 0;   // 0x140615AC0, translated
  virtual bool OverAnyway(uint32_t man) = 0;   // 0x140696E70, translated
  virtual bool Point(uint32_t man, Vec3& to) = 0;  // 0x1406966A0
  virtual bool OwnSpotTaken(uint32_t man) = 0;     // is the ball to his own spot worth more than half (spot_worth)
  virtual bool ProbeOwnSpot(uint32_t man) = 0;     // the angle to that spot probed, 0x140A4E720
  virtual bool Probe(uint32_t man, float bearing, float length, float width, uint8_t a, uint8_t b) = 0;  // 0x140A4E720
  virtual bool Lane(uint32_t man, const Vec3& from, float bearing, float length, float width) = 0;        // 0x140A53DA0
  virtual bool Blocked(int side, const Vec3& from, float bearing, float length, float width) = 0;         // 0x140A4FEA0
  virtual Vec3 BallPlace() = 0;                    // the analysis' +0x2482C
  virtual float Line(int side) = 0;                // the analysis' line of a side, +0x3C + 20 a side
  virtual float LineAt44(int side) = 0;            // +0x44 + 20 a side
  virtual float OwnBearing(int direction, uint32_t man) = 0;  // 0x140439F90
  virtual float AdjustSide(uint32_t man, float side) = 0;  // 0x140695310, 0x140695550, translated
  virtual uint32_t State(int side, int slot) = 0;
  virtual float BearingByAnalysis(int direction, uint32_t man) = 0;  // 0x140A71260
  virtual float BearingTable(uint32_t from, uint32_t to) = 0;        // the analysis' +0x23F7C
  virtual float MeasureFrom(uint32_t of, int other) = 0;             // the analysis' nearest of a man, by rank
  virtual float NearestOpponent(uint32_t man, int group) = 0;        // entry 0 of that side's list
  virtual bool CalledNear(uint32_t man, int group, uint32_t& found) = 0;  // the first of his nearest who is called for
  virtual uint32_t Candidate(uint8_t direction, int k) = 0;          // 0x140A714E0, the side's k-th
  virtual void SortCandidates() = 0;                // the second search's own list
  virtual void NoteCandidate(int group, int count, uint32_t man, float measure) = 0;
  virtual void StartCandidates() = 0;
  virtual float CandidateMeasure(uint8_t direction, uint32_t man) = 0;
  virtual uint32_t Sorted(int k) = 0;
  virtual const Weights& TheWeights() = 0;
  virtual Vec3 BallPlaceSoon() = 0;                // 0x140A6CF70, 0.1 s ahead
  virtual float BallTravel_deg() = 0;              // 0x140A57450, 0x14046F230
  virtual void Move(Vec3& point, float bearing_deg, float by) = 0;  // 0x140A8F7C0
  virtual float BearingOfPoint(const Vec3& point, const Vec3& from) = 0;  // 0x140439E50
  virtual bool CrossLine(const Vec3& from, const Vec3& to, float line, float& part) = 0;  // 0x140A90BE0
  virtual void KeepOnPitch(Vec3& point) = 0;       // 0x140A544D0
  virtual bool ThrowLike(uint32_t man, int what) = 0;  // 0x140A64030
  virtual bool ByTeamOrder(int side, uint32_t man) = 0;  // 0x140A63950 with 10
  virtual bool Listening(uint32_t man) = 0;        // 0x1405C0F00 with this run
  virtual bool Unsafe(uint32_t man, const Vec3& to) = 0;  // 0x1405A3080
  virtual Vec3 VelocityOnBall(uint32_t man) = 0;   // 0x140A6C780, 0.69 s ahead
  virtual float Heading_deg(const Vec3& v) = 0;    // 0x14046F230
  virtual float TurnFromHeading_deg(float from, float heading) = 0;  // 0x14043A020
  virtual float EventSpeed(float speed) = 0;       // 0x14042D470
  virtual float HeadOfBody_deg(uint32_t man) = 0;  // 0x1404AB8E0
};

struct Inside {  // while a rule is at work
  Match& m;
  Rule rule;
  Inside(Match& m, Rule rule) : m(m), rule(rule) { m.Enter(rule); }
  ~Inside() { m.Leave(rule); }
};

inline int SlotOf(uint32_t man) { return man <= 21 ? int(man % 11) : 0; }
inline int GroupOf(int man) { return man >= 11 && man < 22 ? 1 : 0; }  // the side a man plays for
inline int OtherSide(int side) { return uint32_t(side) <= 1 && side == 0 ? 1 : 0; }

// Whether a man's run is over.
bool Stops(Match& m, uint32_t man);
bool Over(Match& m, uint32_t man);
// Who may: the first search, then the man the ball is with or the second search. The answer is PES's: the bits of the picked, 0 none, all ones.
uint32_t Choose(Match& m, Runners& runners);
bool FirstSearch(Match& m, Runners& runners, uint32_t& found);
bool SecondSearch(Match& m, uint32_t& found);
uint32_t Holder(Match& m);
// Its worth, and what that asks.
float Worth(Match& m, Runners& runners, uint32_t man);
bool AlreadyThere(Match& m, uint32_t man);
bool CanBeServed(Match& m, uint32_t man);
bool InsideOfTheBall(Match& m, uint32_t man);
bool CrossComing(Match& m);
bool Crowded(Match& m, uint32_t man);
bool Seen(Match& m, uint32_t man);
bool WayOpen(Match& m, uint32_t man);
bool MayLeaveSecondLine(Match& m, uint32_t man);
// Where to.
float SideToRunTo(Match& m, const Weights& weights, uint32_t man);
bool ByTheBall(Match& m, uint32_t man);
void WhereTo(Match& m, Vec3& to, const Weights& weights, uint32_t man, const Vec3& from, float side);
Vec3 NotedPoint(const Runners& runners, uint32_t man);

}  // namespace pes::diagonal_run
