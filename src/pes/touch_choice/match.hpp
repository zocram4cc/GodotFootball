// What the choice asks. PES's own rules stay PES's: each is named by its address here, with what is known of it (pes_adapter.cpp hands them on).
#pragma once
#include "memory.hpp"

namespace pes::touch_choice {

inline constexpr uint32_t kPlayers = 22, kTeamSize = 11;

class Match {
 public:
  virtual uint32_t Man() = 0;
  virtual int8_t Action(uint32_t player) = 0;          // the motion of his body
  virtual uint16_t Frame(uint32_t player) = 0;
  virtual uint16_t ContactFrame(uint32_t player) = 0;
  virtual bool IsTimed(int action) = 0;                // 0x140A6E450 of it
  virtual bool ContactNow() = 0;                       // 0x140A6E220 of his motion
  virtual bool IsReceiving(int action) = 0;            // 0x140A6E150 or 0x140A6E5E0, INF
  virtual bool IsKind320(int action) = 0;              // 0x140A6E320
  virtual bool Check863350() = 0;                      // 0x141863350, OPEN
  virtual int Delay(uint32_t number) = 0;              // team +0x6A4
  virtual uint32_t MindTick() = 0;
  virtual uint32_t Tick() = 0;
  virtual int Order() = 0;                             // his motion +0x5D0, read again where PES does
  virtual float Facing() = 0;
  virtual Vec3 Where() = 0;
  virtual Vec3 MovePerTick() = 0;
  virtual void Velocity() = 0;                         // into Locals::velocity's answer
  virtual int KindOfCarrier() = 0;                     // 0x140A75BE0
  virtual void Aim() = 0;                              // 0x140A76240, into Locals::aim
  virtual Vec3 AimPoint() = 0;
  virtual float Measure477130() = 0;
  virtual float FpsAsFloat() = 0;
  virtual int Fps() = 0;
  virtual uint32_t PassedTo() = 0;
  virtual uint32_t FirstOfOtherList(int other) = 0;    // analysis +0x24840 + 88 * side
  virtual float ListValue(int side) = 0;               // +4 of that list
  virtual float SoonestOf() = 0;                       // 0x14044E020 for him
  virtual bool AnalysisFlag(uint32_t at, int side) = 0;
  virtual bool BallFlag() = 0;                         // the ball object's first byte
  virtual float BallHeight() = 0;
  virtual float BallMeasure() = 0;                     // 0x140A57650
  virtual Vec3 BallAhead(int frames) = 0;
  virtual float HalfLength() = 0;
  virtual float BoxLine() = 0;
  virtual float BoxHalfWidth() = 0;
  virtual bool Flag9() = 0;                            // the byte handed in fourth

  virtual bool Rule6B4580() = 0;                       // builds its two records first
  virtual int Argument5() = 0;                         // the int the fifth argument points at
  virtual void Rule58BCF0Kicking() = 0;
  virtual bool Rule58BCF0Answers(bool was_71) = 0;
  virtual bool Rule58F220(uint8_t frames) = 0;
  virtual int Rule586A10() = 0;
  virtual bool Rule58BD90(float facing) = 0;
  virtual bool Rule58EB90() = 0;
  virtual bool Rule58E680() = 0;
  virtual bool Rule58F430(uint8_t frames) = 0;
  virtual bool Rule585020(uint8_t Locals::*out) = 0;
  virtual bool Rule58C870(bool was_71) = 0;
  virtual bool Rule587EC0() = 0;
  virtual bool Rule58F600() = 0;
  virtual bool Rule588B60(uint8_t b) = 0;
  virtual bool Rule506BA0(uint8_t which, uint8_t frames) = 0;
  virtual bool Rule5863D0() = 0;
};

void ChooseTouch(Match& match, Choice& choice, Detail& detail, Mind& mind, Locals& locals, int side);

}  // namespace pes::touch_choice
