// 0x140644210: is he good in the air.
#include "men.hpp"

namespace pes::cross_men {

namespace {
constexpr int kHeight = 49, kAirAbility = 29, kHeadingSkill = 6;  // OPEN: which ability and skill
}  // namespace

bool GoodInTheAir(Match& m, const Numbers& n, uint32_t man) {
  const int side = SideOf(int32_t(man));
  const uint64_t of_side = m.SideThing(side);
  const uint8_t height = uint8_t(m.Value(man, kHeight));
  const uint8_t ability = uint8_t(m.Value(man, kAirAbility));
  const bool skill = m.HasSkill(man, kHeadingSkill, of_side);
  if (height >= n.tall_enough) return true;
  if (height >= n.tall && (skill || ability > n.ability_very_good)) return true;
  if (ability < n.ability_good && !skill) return false;
  // Against a yardstick man.
  const float yardstick = m.AirValue(n.yardstick_height, n.yardstick_ability);
  float his = m.HisAirValue(man);
  if (skill) his += n.skill_bonus;
  return !(yardstick > his);
}

}  // namespace pes::cross_men
