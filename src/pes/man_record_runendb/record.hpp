// A record of one man as 0x14063C9F0 writes it for its asker. No address of PES's here (pes_adapter.cpp).
#pragma once
#include <cstddef>
#include <cstdint>

#include "../ball_flight/pes_memory.hpp"
#include "../vectors.hpp"

namespace pes::man_record {

using ball_flight::Vec3;

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;
inline constexpr float kStickShare = 0.5f;  // of what 0x1405AEF10 answers, the turn a receiving man still makes

#pragma pack(push, 1)
struct Record {
  uint32_t man, number, side;
  int32_t from_side_record;  // 0x140A3AE30, OPEN
  float attack_bearing, forward;
  Vec3 at, at_own_way;       // the second with x and z along the way his side attacks, height 0
  float facing;
  int32_t position;          // team +0x4BD4
  uint8_t from_asker[12];    // 0x14063A420, OPEN
  uint32_t from_team;        // 0x140A40BD0, OPEN
  uint32_t from_info;        // 0x14124DAD0 +0x34, OPEN
  uint32_t three[3];         // 0x1408C75C0, OPEN
  uint8_t pad_flag;          // byte +0xD of the pad that plays him, 0 when none does
};
#pragma pack(pop)
static_assert(offsetof(Record, at) == 0x18 && offsetof(Record, facing) == 0x30 && offsetof(Record, from_team) == 0x44 &&
              offsetof(Record, three) == 0x4C && offsetof(Record, pad_flag) == 0x58);

class Match {
 public:
  virtual void Gather(uint32_t man) = 0;  // the five records PES takes of him and his side
  virtual int32_t FromSideRecord(uint32_t number) = 0;
  virtual float AttackHeading() = 0;
  virtual int8_t Forward() = 0;
  virtual Vec3 Where() = 0;
  virtual float Facing() = 0;
  virtual bool IsReceiving() = 0;
  virtual float TurnOfMotion(float facing) = 0;  // 0x140470D60 by half of what 0x1405AEF10 answers
  virtual int32_t Position(uint32_t number) = 0;
  virtual void FromAsker(uint8_t* out) = 0;
  virtual uint32_t FromTeam() = 0;
  virtual uint32_t FromInfo() = 0;
  virtual uint32_t OfThree(int32_t from_side_record, uint32_t index, bool first) = 0;
  virtual uint8_t PadFlag(uint32_t man) = 0;
};

void Fill(Match& match, Record& record, uint32_t man);

}  // namespace pes::man_record
