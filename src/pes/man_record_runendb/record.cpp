// 0x14063C9F0.
#include "record.hpp"

#include "../angles.hpp"

namespace pes::man_record {

void Fill(Match& match, Record& record, uint32_t man) {
  match.Gather(man);
  record.man = man;
  record.side = int32_t(man) >= int32_t(kTeamSize);  // signed, as PES
  record.number = man % kTeamSize;
  record.from_side_record = match.FromSideRecord(record.number);
  record.attack_bearing = Wrapped(match.AttackHeading());
  record.forward = float(match.Forward());
  record.at = match.Where();
  record.at_own_way = {record.forward * record.at.x, 0.0f, record.forward * record.at.z};
  record.facing = match.Facing();
  if (match.IsReceiving()) record.facing = Wrapped(match.TurnOfMotion(record.facing));
  record.position = match.Position(record.number < kTeamSize ? record.number : 0);
  match.FromAsker(record.from_asker);
  record.from_team = match.FromTeam();
  record.from_info = match.FromInfo();
  for (uint32_t i = 0; i < 3; ++i) record.three[i] = match.OfThree(record.from_side_record, i, i == 0);
  record.pad_flag = record.man < kPlayers ? match.PadFlag(record.man) : 0;
}

}  // namespace pes::man_record
