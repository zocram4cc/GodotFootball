// Every number of PES's program behind the place a man lays the ball with his first touch. The values are PES 2021's; this is the one place to change
// them. Those a patch can change lie in PES's file trap.o (docs/re, "trap.o"): they come in as Tuning. Lengths in metres.
#pragma once
#include <initializer_list>

namespace pes::trap_target {

struct Numbers {
  float farther_to_dash_after_a_stop = 1.5f;   // he is to stop with the ball, but a dash is ordered
  float farther_from_a_stand = 0.25f;          // a dash out of a stand after a trap of band 1 (Plan::unknown_70)
};
inline constexpr Numbers kPes;

// Traps with a motion that brings the ball elsewhere than the rule says: so much farther than the rule. Motions are PES's numbers.
enum class Only { kAlways, kInCase14, kNotInCase14 };  // of Plan::unknown_6C
struct Farther {
  float metres;
  std::initializer_list<int> motions;
  Only when = Only::kAlways;
};
inline constexpr Farther kFarther[] = {
    {-1.7f, {0x285, 0xE42}},
    {-1.25f, {0x283}},
    {-1.2f, {0x249}},
    {-0.9f, {0xE16}},
    {-0.9f, {0x3C2}, Only::kNotInCase14},
    {-0.7f, {0xD2A, 0xDE6, 0xE17, 0xF99}},
    {-0.6f, {0x297, 0x34A, 0xD2B, 0xE05, 0x10CE}},
    {-0.5f, {0x284, 0x437, 0xD1B, 0xD36, 0xD49, 0xDE4}},
    {-0.45f, {0xE09}},
    {-0.4f, {0x226, 0xDF7}},
    {-0.3f, {0xDE8, 0xE01}},
    {-0.2f, {0x338, 0xDB4, 0xDF9}},
    {-0.2f, {0x45D}, Only::kInCase14},
    {0.0f, {0x29E, 0xE20}},  // still no lay-up for a kick
    {0.1f, {0x257, 0x280, 0xD37, 0xD43, 0xD51}},
    {0.2f, {0x273, 0x27B, 0xD2E, 0xD67, 0xD68, 0xDEC}},
    {0.2f, {0x3C9}, Only::kInCase14},
    {0.3f, {0x25B, 0x262, 0x264, 0x26D, 0x279, 0x27F, 0xD32, 0xD50, 0xD5C, 0xF7A}},
    {0.4f, {0x24F, 0x263, 0x27C, 0x2CA, 0xD6E}},
    {0.4f, {0x45F}, Only::kInCase14},
    {0.5f, {0x272, 0x27A, 0x2A2, 0x2AA, 0xD2F, 0xD61, 0xD6A, 0xD6C, 0xDAC}},
    {0.55f, {0x275}},
    {0.6f, {0x24C, 0x26C, 0x276, 0x298, 0x2A6, 0xD40, 0xD4E, 0xD56, 0xD60, 0xD66}},
    {0.7f, {0x25E, 0x269, 0x299, 0xD4F, 0xD52, 0xD5F, 0xD70, 0xD9C}},
    {0.75f, {0x3F8, 0xDA5}},
    {0.8f, {0x29D, 0x2D0}},
    {0.9f, {0x29A, 0x2C4, 0xD58}},
    {1.0f, {0x29B, 0x4CF, 0x4D0, 0xD3D, 0xD97}},
    {1.1f, {0xD6F, 0xD78}},
    {1.2f, {0xD8D}},
    {1.25f, {0xD7F, 0xF7C}},
    {1.4f, {0xD6D}},
};
// And those that lay it always as far, whatever the rule says.
inline constexpr Farther kAlwaysAsFar[] = {{0.5f, {0x706, 0xE1E}}, {1.3f, {0xE1D}}};
// This one follows the rule without the dash.
inline constexpr int kNeverForADash = 0xDA8;
// This one binds him to its end.
inline constexpr int kNeverLeftEarly = 0xE42;

}  // namespace pes::trap_target
