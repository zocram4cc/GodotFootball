// Which of a side's men of one state is best placed near the other goal. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../angles.hpp"
#include "../vectors.hpp"

namespace pes::box_man {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11, kNobody = 255;

struct Numbers {
  float most_from_man_m = 46.0f;   // nearer than this to the man asking
  float cone_deg = 120.0f;         // from the goal's middle, back up the pitch
  float cone_m = 20.0f;
  int score_base = 10;
  int second_look_s = 3;           // after this long with nobody, take one by the penalty mark
  int second_look_ranks = 2;
  int state_wanted = 11;           // what 0x142118D20 answers of a man who may be chosen, OPEN
};

inline constexpr Numbers kNumbers{};

class Match {
 public:
  virtual bool IsOnThePitch(uint32_t player) = 0;
  virtual int StateOf(uint32_t number) = 0;
  virtual float Distance(uint32_t a, uint32_t b) = 0;
  virtual float HalfLength() = 0;
  virtual float PenaltyMark() = 0;
  virtual uint8_t ForwardByte() = 0;            // of the side as it was when asked
  virtual uint8_t ForwardByteNow() = 0;
  virtual float Heading() = 0;
  virtual bool IsInCone(uint32_t player, const Vec3& from, float bearing, float cone_deg, float reach_m) = 0;
  virtual float OpponentsMeasure(int other_side, uint32_t player) = 0;  // 0x140A4DCC0, INF the room he has
  virtual float PlaceMeasure(uint32_t player, const Vec3& place) = 0;   // 0x140A4DD60, INF how far he is from it
  virtual int Fps() = 0;
  virtual uint32_t TicksWaited() = 0;           // the asker's own +0x40
  virtual uint32_t ManByThePlace(int side, const Vec3& place, uint8_t rank) = 0;  // 0x140A4EE40
};

uint32_t ChooseMan(Match& match, uint32_t man);

}  // namespace pes::box_man
