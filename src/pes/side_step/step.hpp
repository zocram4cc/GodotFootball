// 0x140925470: one step of the thinking of the man the object is of: a fresh look where play allows it, else what was begun is dropped. The rule; what it
// does to PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

namespace pes::side_step {

class Match {
 public:
  virtual void Prepare() = 0;        // 0x140A5A640 and 0x1408BFC90 where the match has the object at +0x90, then 0x140922FF0
  virtual bool Held606C0() = 0;      // 0x140A606C0, OPEN
  virtual bool Flag1314() = 0;       // the match's +0x1314, OPEN
  virtual int State60550() = 0;      // 0x140A60550 for him: 0, 1, 2 ...
  virtual void Look26890() = 0;      // 0x140926890
  virtual bool Think() = 0;          // 0x140926B00, then marks +0x7CA; true when it chose anew
  virtual void MarkIdle() = 0;       // u16 256 at +0x7CA
  virtual void MarkMoving() = 0;     // u16 0 at +0x7C9
  virtual bool Begun() = 0;          // +0x19E88 is set
  virtual void Restart() = 0;        // 0x140929930 into +0x19E88, 0x14058F0F0 of it
  virtual void Take28FC0() = 0;      // 0x140928FC0
  virtual void ForgetA4F8() = 0;     // +0x1A4F8 cleared if set
  virtual void ForgetC76D() = 0;
  virtual void Finish(bool chose) = 0;  // what every step ends with

 protected:
  ~Match() = default;
};

inline void Step(Match& m) {
  bool chose = false;
  const auto drop = [&] {
    if (!m.Begun()) return;
    m.Restart();
    m.ForgetA4F8();
  };
  const auto think = [&] {
    chose = m.Think();
    if (!chose) {
      drop();
      return;
    }
    m.Restart();
    m.Take28FC0();
    m.ForgetA4F8();
    m.ForgetC76D();
  };

  m.Prepare();
  if (!m.Held606C0()) {
    think();
  } else if (!m.Flag1314()) {
    bool stays = false;
    if (m.State60550() == 0) {
      m.MarkIdle();
      stays = true;
    }
    if (m.State60550() == 1) {
      m.MarkMoving();
      stays = true;
    }
    if (m.State60550() == 2) m.Look26890();
    if (stays) drop();
    else think();
  } else {
    if (m.State60550() != 0) m.MarkMoving();
    else m.MarkIdle();
    drop();
  }
  m.Finish(chose);
}

}  // namespace pes::side_step
