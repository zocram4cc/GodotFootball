// Records of match::registry and the match object itself.
#include "guarded.hpp"

using namespace pes::guarded;

// 0x1404AB5B0: the destructor of match::Analyze's records at +0x40 (constructor 0x1404AAFC0): plain values, and three objects without anything
// of their own (their destructors 0x140456FD0, 0x140456FA0, 0x140457000 only set a base class's table). Nothing to give back.
PES_GUARDED(1404AB5B0) {}
// 0x14041C8F0(match, rematch), called right after a match::Match is made and right before it goes: 7 bytes long, the length of `mov [rcx+disp32], dl; ret`,
// and +0x7BC is the one byte the class reads (0x1404134EB: keep the data of both teams; 0x14041AC65: load all men at once) and nobody else sets.
PES_GUARDED(14041C8F0) {
  constexpr uint64_t kMatchIsRematch = 0x7BC;
  s.wr(s.gpr[RCX] + kMatchIsRematch, uint8_t(s.gpr[RDX]), 1);
}
// 0x140A740A0: first values of one side's match::registry::CameraSettings, three groups of five bytes (0x140A740C0 copies the third over the first
// where they are in range: camera type below 14, a switch, three steps up to 10). These are the values of the captured match, the same for both
// sides; which of them are PES's own defaults and which the user's settings is not known.
PES_GUARDED(140A740A0) {
  constexpr uint8_t kSettings[15] = {10, 0, 2, 2, 0, 10, 0, 2, 2, 0, 3, 1, 1, 7, 0};
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), kSettings, sizeof kSettings);
}
// 0x140A6F410, 0x140A6F530, 0x140A6EBC0: constructors of parts of match::registry::AnalyzeInfo. Whatever they write is gone before anybody reads it: the
// record's own constructor (0x140A6F240) ends with its Clear (0x140A71C30), which sets all of it to zero first.
PES_GUARDED(140A6F410) { s.gpr[RAX] = s.gpr[RCX]; }
PES_GUARDED(140A6F530) { s.gpr[RAX] = s.gpr[RCX]; }
PES_GUARDED(140A6EBC0) { s.gpr[RAX] = s.gpr[RCX]; }
// 0x140A64DD0: constructor of match::registry::CameraInfo: where the camera stands and looks, which the camera writes at every frame.
PES_GUARDED(140A64DD0) {
  constexpr uint64_t kCameraInfoBytes = 0x58;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kCameraInfoBytes);
  s.gpr[RAX] = s.gpr[RCX];
}
// 0x140A85F40: constructor of match::registry::FieldInfo: the pitch in metres, the values of the captured match. Half length and half width to the lines'
// outer edge, half the goal's width, its height, then the areas, the spot, the nets and the lines' width.
PES_GUARDED(140A85F40) {
  constexpr uint32_t kField[18] = {0x42523d70, 0x42083d70, 0x406a3d71, 0x401c28f6, 0x423c3d70, 0x41128f5c, 0x42108f5c, 0x41a0f5c2, 0x42263d70,
                                   0x40200000, 0x3f8e0000, 0x4015c000, 0x424cb000, 0x42594800, 0x4259bc00, 0x3df5c28f, 0x3df5c28f, 0x41126666};
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), kField, sizeof kField);
  s.gpr[RAX] = s.gpr[RCX];
}
