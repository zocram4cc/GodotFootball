// PES's tests of the men around a cross: who is good in the air, who goes in, whom it is meant for and where he will meet it. The rules; what they ask of
// PES's match is Match (pes_adapter.cpp). They write nothing of the match. Sides and men as in ../run_searches/searches.hpp.
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::cross_men {

using carrier::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeam = 11, kNobody = 255;

inline int SideOf(int32_t man) { return man >= int(kTeam) && man < int(kPlayers) ? 1 : 0; }
inline uint32_t NumberOf(uint32_t man) { return man < kPlayers ? man % kTeam : 0; }

struct Ranked {
  int32_t man;
  float squared_m;
};

// The men ranked from a point: both sides' eleven, and each man's place in his side's.
struct Ranking {
  Ranked entry[kPlayers];
  uint8_t unknown_B0[2], place_of[kPlayers];
};
static_assert(sizeof(Ranking) == 200);

class Match {
 public:
  // The match, the ball, the pitch.
  virtual const Vec3& Ball() = 0;
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual float GoalAreaHalfWidth() = 0;
  virtual uint32_t BallHolder() = 0;
  virtual uint32_t NextOnBall() = 0;
  virtual uint32_t CrossingMan(int side) = 0;  // 0x1405969B0
  virtual bool OnPitch(uint32_t man) = 0;
  virtual float LineOfSide44(int side) = 0;    // OPEN

  // A side.
  virtual int8_t Forward(int side) = 0;
  virtual float SideHeading(int side) = 0;
  virtual uint32_t SideMan78(int side) = 0;
  virtual bool FourMenForced(int side) = 0;
  virtual int CrossSetting(int side) = 0;
  virtual bool TeamOrder(int side, int order, uint32_t man) = 0;  // 0x140A63950; man 255: the side's
  virtual bool ManOrdered(int side, uint32_t man) = 0;            // 0x140A42210 of the team's +0xC48, OPEN
  virtual int RoleOf(int side, uint32_t number) = 0;              // +0xA2A0
  virtual int RoleOfPlan(int side, uint32_t number) = 0;          // +0x3FB8 of +0xC48
  virtual int PositionOf(int side, uint32_t number) = 0;          // +0x4C00
  virtual int PlanNote7BE0(int side, uint32_t number) = 0;        // OPEN
  virtual float PlanAcross(int side, uint32_t number) = 0;        // +0x3F0C of +0xC48, 12 bytes a man
  virtual int Value8E08(int side, uint32_t number) = 0;           // 0x1408C51F0(2, 3) of the team's +0x8E08, OPEN: 0 to 3

  // A man.
  virtual const Vec3& Place(uint32_t man) = 0;
  virtual int Value(uint32_t man, int which) = 0;  // 0x140A61E00
  virtual uint64_t SideThing(int side) = 0;                       // 0x140A489D0, handed to the skill test
  virtual bool HasSkill(uint32_t man, int which, uint64_t thing) = 0;  // 0x140A64230
  virtual float AirValue(float height, float ability) = 0;        // 0x140A6DEF0
  virtual float HisAirValue(uint32_t man) = 0;                    // 0x140A6DF00

  // The functions of this and the neighbouring module, as PES calls them.
  virtual uint8_t MenForTheCross(int side) = 0;            // 0x140642D00
  virtual bool CrossIsOn(int side, uint32_t holder) = 0;   // 0x140643A30
  virtual bool MayGoForACross(uint32_t man) = 0;           // 0x1405A8290
  virtual bool CrosserHasRoom(int side) = 0;               // 0x140643F50
  virtual bool StaysBack(uint32_t man) = 0;                // 0x140645BA0
  virtual bool MovedAside(uint32_t man, float margin) = 0;  // 0x140A4C9A0
  virtual bool InTheWayToGoal(uint32_t man) = 0;           // 0x1405A4830(man, 0, 1)
  virtual bool Check5A4790(int32_t asked) = 0;             // (asked, 0, 1, 0)
  virtual bool Check5AAF00(int side) = 0;
  virtual bool Past(float a, float b, uint8_t forward, float slack) = 0;  // 0x140A4C720
  virtual const Ranked* RankedFromGoal(int8_t forward) = 0;                // 0x140A714A0: both sides' eleven
  virtual uint8_t PlaceInOtherRanking(int8_t forward, uint32_t man) = 0;   // 0x140A714E0, its byte at +0xB2

  // Where the cross is met.
  virtual float Line599E90(int side, uint32_t man) = 0;  // how far up he should be, OPEN
  virtual Vec3 PointOf76240(uint32_t man) = 0;           // OPEN name
  virtual int PositionCode(uint32_t man) = 0;            // 0x140A580A0 of his player record
  virtual Vec3 RunOn(const Vec3& from, float heading, float metres) = 0;  // 0x140A8F7C0
  virtual uint8_t PointsAhead(uint32_t man) = 0;         // 0x140A6E6B0 of his motion
  virtual const Vec3& PointAhead(uint32_t man, uint8_t i) = 0;  // 0x140A76210
  // 0x140A90D80: where the way from `a` to `b` crosses the line from `left` to `right`; false when it does not.
  virtual bool Crosses(Vec3& at, const Vec3& a, const Vec3& b, const Vec3& left, const Vec3& right) = 0;

  // A free man for the cross.
  virtual Vec3 Point4DB20(int8_t forward) = 0;                     // OPEN: a point the cross would go to
  virtual const Ranking& RankedFromMan(uint32_t man) = 0;          // analysis +0x22E4C, 200 bytes a man
  virtual bool CrossReaches(uint32_t man, const Vec3& from, const Vec3& to, float reach_m, float room_m) = 0;  // 0x140A53D30

  // The man who crosses (PES's player record and what he is doing).
  virtual int Record14(uint32_t man) = 0;
  virtual int Record1C(uint32_t man) = 0;
  virtual int Record20(uint32_t man) = 0;
  virtual float Record38(uint32_t man) = 0;
  virtual uint8_t Record45(uint32_t man) = 0;
  virtual int Record48(uint32_t man) = 0;
  virtual int Record13AC(uint32_t man) = 0;
  virtual int Record13C4(uint32_t man) = 0;
  virtual int Record1490(uint32_t man) = 0;
  virtual int Record1494(uint32_t man) = 0;
  virtual int8_t Doing(uint32_t man) = 0;        // 0x140A48910, byte 1
  virtual float KickHeading(uint32_t man) = 0;   // the same record's +0x11C
  virtual bool HumanSteers(uint32_t man) = 0;    // one of the 24 controllers has him and is not the computer's
  virtual float DirectionFromTo(uint32_t from, uint32_t to) = 0;  // analysis +0x23F7C, degrees
  virtual float DirectionStick(uint32_t man) = 0;                 // analysis +0x247D4
  virtual uint8_t Depth247BE(uint32_t man) = 0;
  virtual float RankDistance247(uint32_t index) = 0;              // analysis +0x24710, 8 bytes each
  virtual float Squared4C8EA0(uint32_t from, uint32_t to) = 0;    // 0x1404C8EA0
  virtual float AngleBetween(float a, float b) = 0;               // 0x14043A0A0

 protected:
  ~Match() = default;
};

// air.cpp. 0x140644210.
bool GoodInTheAir(Match& m, const Numbers& n, uint32_t man);
// going_in.cpp. 0x140642810: he is one of as many as the side sends in. 0x140644320: nobody else of his kind can stay out.
bool IsOneGoingIn(Match& m, const Numbers& n, int32_t man);
bool NobodyElseToStayOut(Match& m, const Numbers& n, int32_t man);
// meant_for.cpp. 0x1405A7BE0, 0x1405A7FE0, 0x140596240.
bool CrossIsForHim(Match& m, const Numbers& n, int32_t man);
bool CrossMayBeForHim(Match& m, const Numbers& n, int32_t man, bool by_his_move);
bool NoMateBeforeHim(Match& m, const Numbers& n, int32_t man);

// target.cpp. 0x140596C30: where he will meet the cross.
Vec3 CrossTarget(Match& m, const Numbers& n, uint32_t man);
// free_man.cpp. 0x140617A10: a man of the side in front of goal whom the cross can reach, or kNobody.
uint32_t FreeManForTheCross(Match& m, const Numbers& n, int side);

}  // namespace pes::cross_men
