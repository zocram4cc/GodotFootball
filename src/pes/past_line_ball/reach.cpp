#include "reach.hpp"

#include <cmath>

namespace pes::past_line_ball {

Answer FirstFrameHeCanTake(Asks& ask, const Numbers& numbers) {
  Answer answer;
  if (!ask.MayAsk() || numbers.other_within > ask.OtherSideNear()) return answer;
  ask.Prepare();
  int frame = ask.FirstFrame();
  if (frame >= ask.EndFrame()) return answer;
  do {
    float x = 0.0f, z = 0.0f;
    ask.ReadBall(frame, x, z);
    const float along = std::fabs(x);
    if (!(ask.PitchEnd() + numbers.past_end_m > along) && !(std::fabs(z) > ask.PitchZ1C())) {
      if (along > ask.PitchFirst() - numbers.short_of_far_m) return answer;
      const Try at = ask.TryAt(frame, numbers.action);
      if (at.taken) return {true, true, frame, at.word_18};
      if (at.kind == 2 || numbers.least_result > at.value_4c) return answer;
      if (at.kind == 0 && at.later_frame > 0) {
        answer.writes_frame = true;
        answer.frame = at.later_frame;
        return answer;
      }
    }
    ++frame;
  } while (frame < ask.EndFrame());
  return answer;
}

}  // namespace pes::past_line_ball
