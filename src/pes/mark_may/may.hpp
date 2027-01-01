// Whether a defender may take an opponent to mark (0x140527E10). The keeper never; a man of role 1 only under conditions.
#pragma once

#include <cstdint>

namespace pes::mark_may {

inline constexpr int32_t kNotThisRun = 109, kKeeper = 0, kTheRole = 1;
inline constexpr float kSpotSlack_m = 2.0f, kBallFar_m = 20.0f;

class Match {
 public:
  virtual bool Barred() = 0;          // 0x140A3C9B0, of the defender
  virtual int32_t Run() = 0;          // what the side's orders have him do
  virtual int32_t Role() = 0;
  virtual bool MustBeMarked() = 0;    // 0x14062C400, of the opponent
  virtual bool Concept() = 0;         // 0x140A63950 (11, whole team)
  virtual bool IsUrgent() = 0;
  virtual bool IsTheNamedDefender() = 0;  // the side's +0x4B40
  virtual bool IsTheNamedTarget() = 0;    // the side's +0xB8D0
  virtual bool TargetCentral() = 0;       // |z| within the pitch's inner width
  virtual bool SpotCentral() = 0;         // the defender's spot within it, 2 m to spare
  virtual bool BallFar() = 0;             // 20 m from the opponent along the pitch
  virtual bool Also() = 0;                // 0x14052C440
 protected:
  ~Match() = default;
};

bool MayMark(Match& match);

}  // namespace pes::mark_may
