#include "pes_match_drawing.hpp"

#include <cstdint>
#include <cstring>

namespace {

constexpr uint64_t kResources = 0x1437F4810;                     // the manager 0x141E92C20 returns, a pointer
constexpr uint64_t kLightListSlot = 0x88;                        // manager: draw::load::LightList* (kind 17 of 0x141E95290)
constexpr uint64_t kListHead = 0x28, kNodeEntry = 0x10;          // a std::list; node: the entry
constexpr uint64_t kEntryFile = 0x30, kFilePackage = 0x18;       // draw::LightConfigFile*; its cobra::rc::lightpackage::LightPackage*
constexpr uint64_t kPackageLoad = 0x10;                          // what the drawing loads; its first word is the state
constexpr uint32_t kLoaded = 4;                                  // the state 0x1419C91D0 asks for

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

}  // namespace

// RE-SHIM: a render command (0x1419C8CB0) starts the load and the drawing steps it (0x1419C9450). A package without light data is
// "loaded" there at once (0x1419C95BF), and that is the answer here: GF does not draw a scene's own lights yet.
void AnswerLightPackages() {
  const uint64_t manager = At<uint64_t>(kResources), list = manager ? At<uint64_t>(manager + kLightListSlot) : 0;
  if (!list) return;
  const uint64_t head = At<uint64_t>(list + kListHead);
  for (uint64_t node = At<uint64_t>(head); node != head; node = At<uint64_t>(node)) {
    const uint64_t file = At<uint64_t>(At<uint64_t>(node + kNodeEntry) + kEntryFile);
    const uint64_t package = file ? At<uint64_t>(file + kFilePackage) : 0, load = package ? At<uint64_t>(package + kPackageLoad) : 0;
    if (load) std::memcpy(reinterpret_cast<void*>(load), &kLoaded, sizeof kLoaded);
  }
}

// PES's menu system draws its movies every frame (DrawListener 0x140E934F0 -> 0x141F94EB0, a layer of them in 0x14001DC20). Nothing here draws
// them: Godot draws the menus and the popups itself, from the movies' own trees. Started from the main menu the whole menu stays up behind the
// match and drawing it took 4 ms of each frame; the match and what it tells are the same without it, frame for frame.
void __wrap_draw_layer(PesState&) {}
