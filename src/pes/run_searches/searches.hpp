// Searches several kinds of run share: is a cross on, how many go in for it, may this man go, is another better placed, and has the man out wide the room
// to cross. The rules; what they ask of PES's match is Match (pes_adapter.cpp). They write nothing of the match.
//
// Sides are 0 and 1, men 0 to 21 (side * 11 + number). "Up" is metres from the halfway line towards the goal the side attacks: forward * x. "Across" is z.
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::run_searches {

using carrier::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeam = 11, kNobody = 255;

// PES's pitch, in metres from its centre (at match +0x2AA8).
struct Lines {
  float half_length, unknown_04, goal_half_width, unknown_0C, goal_area_line, goal_area_half_width, box_line, box_half_width, penalty_mark;
};

// The men ranked from a goal (0x140A714A0): first the one side's eleven, then the other's.
struct Ranking {
  struct Entry {
    int32_t man;
    float squared_m;
  } entry[kPlayers];
  uint8_t unknown_B0[2], place_of[kPlayers];  // place_of[man]: which of his side's entries is his
};
static_assert(sizeof(Ranking::Entry) == 8);

inline int SideOf(int32_t man) { return man >= int(kTeam) && man < int(kPlayers) ? 1 : 0; }
inline uint32_t NumberOf(uint32_t man) { return man < kPlayers ? man % kTeam : 0; }

// Everything the rules ask. Each call is PES's; the order a rule makes them in is PES's order.
class Match {
 public:
  // The ball and the pitch.
  virtual uint32_t BallHolder() = 0;   // 0x140A627E0; above 21: nobody
  virtual uint32_t NextOnBall() = 0;   // the man the ball goes to, OPEN name
  virtual const Vec3& Ball() = 0;
  virtual float BallHeight() = 0;
  virtual const Lines& Pitch() = 0;
  virtual float LineOfSide40(int side) = 0;  // OPEN: two values a side keeps beside the ball (+0x40 and +0x44, 20 bytes a side)
  virtual float LineOfSide44(int side) = 0;

  // A side.
  virtual int8_t Forward(int side) = 0;          // +1 or -1 along x
  virtual float SideHeading(int side) = 0;       // degrees, the team's +0x250
  virtual float AttackHeading(int8_t forward) = 0;
  virtual uint32_t SideMan78(int side) = 0;      // OPEN: the man the team keeps at +0x78
  virtual bool FourMenForced(int side) = 0;      // the team's byte +0xB8A2, OPEN
  virtual int CrossSetting(int side) = 0;        // the team's +0xB8A4, OPEN
  virtual void Asked8E08(int side) = 0;          // 0x1408C52E0 on the team's +0x8E08; the answer is not used
  virtual bool TeamOrder(int side, int order) = 0;                      // 0x140A63950
  virtual bool KeptByConcept(int side, uint32_t number, uint32_t man) = 0;  // 0x140A41B30 and not 0x140A41B80, concept 1
  virtual int RoleOf(int side, uint32_t number) = 0;                    // the team's tactic role, +0xA2A0
  virtual int PositionOf(int side, uint32_t number) = 0;                // +0x4C00
  virtual bool Flag29C(int side, uint32_t number) = 0;                  // +0x29C, 64 bytes a man
  virtual int ValueB748(int side, uint32_t number) = 0;                 // OPEN
  virtual bool CrossIsOn(int side, uint32_t holder) = 0;               // 0x140643A30 (window.cpp)
  virtual bool SideCrosserHasRoom(int side) = 0;                        // 0x140643F50 (room.cpp)
  virtual bool ManStaysBack(uint32_t man) = 0;                          // 0x140645BA0 (stays_back.cpp)
  virtual bool MayComeFromBehind(int side) = 0;                         // 0x1405A5240, OPEN name
  virtual float CrossingLine(int side) = 0;                             // 0x140599D90: how far up a man should be

  // A man.
  virtual const Vec3& Place(uint32_t man) = 0;
  virtual float Facing(uint32_t man) = 0;
  virtual bool OnPitch(uint32_t man) = 0;
  virtual uint8_t Depth247BE(uint32_t man) = 0;        // OPEN: a byte the analysis keeps for each man
  virtual bool InTheWayToGoal(uint32_t man) = 0;       // 0x1405A4830(man, 0, 1)
  virtual const Vec3& PointOf76240(uint32_t man) = 0;  // 0x140A76240 of his motion
  virtual bool Check644210(uint32_t man) = 0;          // two tests not yet written by hand
  virtual bool Check644F10(uint32_t man) = 0;
  virtual bool Check644B80(uint32_t man) = 0;
  virtual bool Check644650(uint32_t man) = 0;
  virtual bool Check644930(uint32_t man) = 0;
  virtual bool Check645920(uint32_t man) = 0;
  virtual bool MovedAside(uint32_t man, float margin) = 0;  // 0x140A4C9A0
  virtual float SquaredFromHolderOrNext(uint32_t man) = 0;  // 0x1404C8E60
  virtual int PositionCode(uint32_t man) = 0;               // 0x140A580A0 of his player record
  virtual uint8_t Record26(uint32_t man) = 0;               // 0x14124DAD0 of his player record, +0x26 and +0x34
  virtual uint8_t Record34(uint32_t man) = 0;
  virtual Vec3 Velocity(uint32_t man) = 0;                  // 0x140A6C6D0, metres a tick, still below 2.5 km/h
  virtual float RunsTo(uint32_t man) = 0;                   // 0x140458740: the direction, degrees
  virtual bool OtherAhead(uint32_t man, float heading, float half_deg, float length_m) = 0;  // 0x140A4E3F0
  virtual int CrowdAround(uint32_t man, float metres) = 0;  // 0x140A4E250
  virtual bool Near6E300(uint32_t man) = 0;                 // 0x140A6E300 of the byte at 0x140A48910(man) + 1, OPEN
  virtual bool OtherInCone(uint32_t man, float heading, float half_deg, float length_m, bool sixth, bool seventh) = 0;  // 0x140A4E720

  // Lists and geometry.
  virtual const Ranking& RankedFromGoal(int8_t forward) = 0;                          // 0x140A714A0
  virtual const Ranking& RankedOfOtherWay(int8_t forward) = 0;                        // 0x140A714E0
  virtual float SquaredFromRankPoint(const Ranking& list, uint32_t man) = 0;          // 0x14044E020
  virtual float SquaredFromGoal(int8_t forward, uint32_t man) = 0;                    // 0x14061E7C0
  virtual bool Past(float a, float b, uint8_t forward, float slack) = 0;              // 0x140A4C720
  virtual float AngleBetween(float a, float b) = 0;                                   // 0x14043A0A0
  virtual float AngleToHeading(float facing, float heading) = 0;                      // 0x14043A020
  virtual float Heading(const Vec3& from, const Vec3& to) = 0;                        // 0x140439EF0
  virtual float Atan2(float x, float z) = 0;                                          // 0x140A92D40, radians
  virtual float LaneWidth(uint8_t kind, float length_m) = 0;                          // 0x140A72FB0 from the ball
  virtual float KmhToATick(float kmh) = 0;                                            // 0x14043C430
  virtual float TicksPerSecond() = 0;

  // The ball's last event and where things will be.
  virtual uint32_t EventKind() = 0;            // 0x140A3E190(0): its first word
  virtual int AreaOfBall(int8_t forward) = 0;  // 0x140A4F1E0
  virtual Vec3 EventEnd() = 0;                 // 0x140A6CBD0 of the event's +0x50
  virtual uint32_t CrossingMan(int side) = 0;     // 0x1405969B0
  virtual uint32_t Excluded63020(int side) = 0;   // 0x140A63020: the man who plays the ball in, OPEN name
  virtual Vec3 TargetOf596C30(uint32_t man) = 0;  // 0x140596C30
  virtual void TicksOf401C0(int side, uint32_t number, uint32_t& from, uint32_t& to) = 0;  // the man's record +4 and +8
  virtual int TicksToReach(uint32_t man, const Vec3& point) = 0;                          // 0x140655660

 protected:
  ~Match() = default;
};

// window.cpp. 0x140643A30: a cross from this man of the side is on (the ball is in the window for it).
bool IsCrossOn(Match& m, const Numbers& n, int side, uint32_t holder);
// men_wanted.cpp. 0x140642D00: how many men the side sends in, 2 to 4.
uint8_t MenForTheCross(Match& m, const Numbers& n, int side);
// better_placed.cpp. 0x1406431E0: false when another is better placed; `found` is set only if he is clearly so.
bool NoBetterPlacedMan(Match& m, const Numbers& n, int32_t man, int32_t& found, bool keep_blocking);
// stays_back.cpp. 0x140645BA0.
bool StaysBack(Match& m, const Numbers& n, int32_t man);
// room.cpp. 0x140643F50: the side's man on the ball is out wide with nobody close before him.
bool CrosserHasRoom(Match& m, const Numbers& n, int side);
// may_go.cpp. 0x1405A8290.
bool MayGoForACross(Match& m, const Numbers& n, int32_t man, bool wide_only);

}  // namespace pes::run_searches
