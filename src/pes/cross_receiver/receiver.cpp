#include "receiver.hpp"

#include <cmath>

namespace pes::cross_receiver {
namespace {

float SideSign(float across) { return 0.0f > across ? -1.0f : 1.0f; }

}  // namespace

bool TakesMyPlace(float mine, float his, float ball, const Numbers& numbers) {
  const float ball_side = SideSign(ball);
  const bool i_am_on_its_side = SideSign(mine) == ball_side, he_is = SideSign(his) == ball_side;
  // Both on the ball's side and he farther from it, or both away from it and he nearer to it.
  if (i_am_on_its_side && he_is && std::abs(double(his - ball)) > std::abs(double(mine - ball))) return true;
  if (!i_am_on_its_side && !he_is && std::abs(double(mine - ball)) > std::abs(double(his - ball))) return true;
  // PES's bug: it squares his place where it meant his side, so this asks whether his square is my side's 1.
  return numbers.covered.level_with > float(std::abs(double(mine - his))) && SideSign(mine) == his * his;
}

}  // namespace pes::cross_receiver
