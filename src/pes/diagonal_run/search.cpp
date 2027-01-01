// The two searches: which of the side's men is sent off before any man is asked what his run would be worth.
#include <cmath>

#include "diagonal.hpp"
#include "numbers.hpp"

namespace pes::diagonal_run {

using N = Numbers;

namespace {
constexpr int kMen = 11;
uint32_t Frames(Match& m, float seconds) { return uint32_t(int64_t(m.FramesPerSecond() * seconds + 0.5f)); }
}  // namespace

// The first: down the side's list (0x140A714E0), a man the run may be given to who has rested and has a point to run to.
bool FirstSearch(Match& m, Runners& runners, uint32_t& found) {
  Inside in(m, Rule::kFirstSearch);
  const uint8_t direction = m.GivenDirection();
  const uint32_t holder = m.AskedHolder(m.Side());
  m.AskOfSide(m.Side());
  for (int k = 0; k < kMen; ++k) {
    const uint32_t man = m.Candidate(direction, k);
    if (man > 21) break;
    if (man == holder) continue;
    const int slot = int(man % 11);
    if (!m.MayTake(m.GivenState(slot), man)) continue;
    if (m.RecordBit(man, 21)) continue;  // OPEN what it says
    const uint32_t rest = Frames(m, N::kFirstRestAfterRun_s);
    if (m.FramesSince(man, N::kDiagonal) < rest) continue;
    if (m.Busy(man)) continue;
    if (!m.FirstFits(man)) continue;
    Vec3 to{0.0f, 0.0f, 0.0f};
    if (!m.Point(man, to)) continue;
    found |= 1u << slot;
    runners.to = to;
    return true;
  }
  return false;
}

// The second: the same list again, best measure first, with those on the far side of the ball marked down. A man is asked if he is called for,
// flagged, or can be served by the man on the ball.
bool SecondSearch(Match& m, uint32_t& found) {
  Inside in(m, Rule::kSecondSearch);
  uint32_t holder = m.ManWithBall();
  const bool has_ball = m.SideHasBall(m.Side());
  if (holder > 21 && has_ball) holder = m.TeamsMan(m.Side());
  if (holder > 21) return false;
  const uint8_t direction = m.GivenDirection();

  m.StartCandidates();
  int counts[2] = {0, 0};
  for (int k = 0; k < kMen; ++k) {
    const uint32_t man = m.Candidate(direction, k);
    if (man > 21) break;
    float measure = m.CandidateMeasure(direction, man);
    const float ball_z = m.BallPlace().z, z = m.Body(man).z;
    const float his_side = 0.0f > z - ball_z ? -1.0f : 1.0f;
    const float middle = 0.0f > 0.0f - ball_z ? -1.0f : 1.0f;
    if (his_side == middle) measure -= N::kWrongSide;
    const int group = man >= 11 ? 1 : 0;
    m.NoteCandidate(group, counts[group]++, man, measure);
  }
  m.SortCandidates();

  const float box = m.ThePitch().box_half_width;
  for (int k = 0; k < kMen; ++k) {
    const uint32_t man = m.Sorted(k);
    if (man > 21) break;
    if (holder == man) continue;
    const int slot = int(man % 11);
    const uint32_t state = m.GivenState(slot);
    if (state == N::kDiagonal) continue;
    if (m.Freedom(state) < N::kStateReady) continue;
    if (state == N::kPassStation) {
      if (m.HeldBack(slot)) continue;
    } else if (state == N::kSecondLine) {
      bool left_alone = false;
      for (const int position : N::kPositionsNotFromState1E)
        if (m.PlayingPosition(man) == position) {
          left_alone = true;
          break;
        }
      if (left_alone) continue;
    }

    const bool called = m.Called(man);
    const bool flagged = m.Flagged(slot);
    const bool served = CanBeServed(m, man);
    if (!flagged && !called && !served) continue;
    if (m.RecordBit(man, 21)) continue;
    if (!m.Flag593(man) && !m.SideHasBallValue(m.Side())) continue;

    if (!served) {
      if (called) {  // he set off a moment ago and is still getting going
        const uint32_t frames = m.FramesInAction(m.Side(), slot);
        if (frames > Frames(m, N::kJustSetOff_s) && frames < Frames(m, N::kStillTurning_s) && m.Grade(man) >= N::kGoodGrade) {
          const Vec3 v = m.VelocityAhead(man);
          const float speed = m.Root(v.z * v.z + v.x * v.x);
          if (speed > m.Speed(N::kTurningSpeed)) continue;
        }
        if (m.RecordBit(man, 32)) continue;
      }
      if (!flagged) {
        const uint32_t rest = Frames(m, N::kSecondRestAfterRun_s);
        if (m.FramesSince(man, N::kDiagonal) < rest) continue;
      }
    }
    const uint32_t post = Frames(m, N::kRestAfterPostPlay_s);
    if (m.FramesSince(man, N::kPostPlayState) < post) continue;
    if (m.Marker(man) > 21) continue;
    if (m.Busy(man)) continue;
    if (m.Beyond(man, N::kAtOnce)) continue;
    if (called && std::fabs(m.BallPlace().z) > box + N::kBeyondBox) continue;
    if (state == N::kSecondLine) {
      const uint8_t position = uint8_t(m.PlayingPosition(man));
      if ((uint8_t(position - 2) & 0xEE) != 0 || position == 0x12) {  // all but positions 2, 3 and 0x13
        if (m.OwnSpotTaken(man)) continue;
        if (!m.ProbeOwnSpot(man)) continue;
      }
    }
    if (!m.SecondFits(man)) continue;
    found |= 1u << slot;
    return true;
  }
  return false;
}

}  // namespace pes::diagonal_run
