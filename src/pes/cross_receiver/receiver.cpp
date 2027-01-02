#include "receiver.hpp"

#include <cmath>

namespace pes::cross_receiver {
namespace {

float SideSign(float across) { return 0.0f > across ? -1.0f : 1.0f; }

}  // namespace

bool TakesMyPlace(float mine, float his, float ball, bool one_of_the_four, const Numbers& numbers) {
  const float ball_side = SideSign(ball);
  const bool i_am_on_its_side = SideSign(mine) == ball_side, he_is = SideSign(his) == ball_side;
  // Both on the ball's side and he farther from it, or both away from it and he nearer to it.
  if (i_am_on_its_side && he_is && std::abs(double(his - ball)) > std::abs(double(mine - ball))) return true;
  if (!i_am_on_its_side && !he_is && std::abs(double(mine - ball)) > std::abs(double(his - ball))) return true;
  // Near enough and on my side. PES's bug, for the men handed to it: it squares his place where it meant his side, so there this asks
  // whether his square is my side's 1.
  return numbers.covered.level_with > float(std::abs(double(mine - his))) && SideSign(mine) == (one_of_the_four ? his * his : SideSign(his));
}

bool IsACrossingPlace(float across, float up, float goal_area_half_width, float box_line, float box_half_width, const Numbers& numbers) {
  const auto& n = numbers.sent;
  const float wide = float(std::abs(double(across)));
  if (wide > box_half_width + n.too_wide_beyond || goal_area_half_width > wide) return false;
  return !(up > box_line) && !(box_line - n.back_from_box > up);
}

bool SpotSuits(float spot_across, float ball_across, const Numbers& numbers) {
  if (!(numbers.sent.spot_near > float(std::abs(double(spot_across))))) return true;
  return SideSign(spot_across) == SideSign(ball_across);
}

float WideEnough(float up, float half_length, float box_line, float box_half_width, float field_8) {
  float part = 0;
  if (!(box_line >= up)) part = up >= half_length ? 1.0f : (up - box_line) / (half_length - box_line);
  part *= 100;
  return (field_8 - box_half_width) * part / 100 + box_half_width;
}

}  // namespace pes::cross_receiver
