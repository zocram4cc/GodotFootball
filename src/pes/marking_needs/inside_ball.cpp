#include "inside_ball.hpp"

#include <cmath>

namespace pes::marking_needs {

float InsideBallWeight(InsideQuestions& q, const Numbers& n) {
  const float already = q.Already();
  if (!q.Asks62180()) return already;
  float x, z, ball_x, ball_z;
  q.Him(x, z);
  q.Ball(ball_x, ball_z);
  const float dz = z - ball_z, dx = x - ball_x;
  const float far = std::sqrt(dz * dz + dx * dx);
  const float across = dz * (0.0f <= ball_z || std::isnan(ball_z) ? 1.0f : -1.0f);

  float place = 0.0f;
  if (n.inside_none_m < across && across < n.level_none_m) {
    if (across < n.inside_full_m)
      place = (across - n.inside_none_m) / 5.0f;
    else if (!(n.level_full_m < across))
      place = 1.0f;
    else
      place = (across - n.level_none_m) / -6.0f;
  }

  const float off = std::fabs(ball_z);
  float wide = 0.0f;
  if (n.ball_wide_from_m < off) wide = off < n.ball_wide_to_m ? (off - n.ball_wide_from_m) / 10.0f : 1.0f;

  float close = 1.0f;
  if (!(n.ball_close_m >= far)) close = far < n.ball_far_m || std::isnan(far) ? (far - n.ball_far_m) / -10.0f : 0.0f;

  q.AsksOtherTeam();
  const float weight = wide * place * close;
  return weight > already ? weight : already;
}

}  // namespace pes::marking_needs
