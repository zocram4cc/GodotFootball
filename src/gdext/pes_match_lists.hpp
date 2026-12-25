#pragma once

#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <optional>

#include "gdext/pes_library.hpp"
#include "pes/exe.hpp"
#include "pes/match_lists.hpp"

namespace godot {

// What PES's menus before a match offer, from the user's install, its PES2021.exe among it (docs/re/pes-re-prematch-menu.md).
class PesMatchLists : public RefCounted {
  GDCLASS(PesMatchLists, RefCounted)

 public:
  Error open(const Ref<PesLibrary>& library);
  TypedArray<Dictionary> balls() const;     // number, name
  TypedArray<Dictionary> stadiums() const;  // number, name
  TypedArray<Dictionary> leagues() const;   // competition, flag (0: none), name, teams
  String text(int number) const;            // of the menus, by PES's number: the section's above 16 bits
  PackedInt32Array words(int64_t address, int count) const;  // a table of the game's code, by its address there; empty when it holds none

 protected:
  static void _bind_methods();

 private:
  pes::MatchLists lists_;
  pes::MenuTexts texts_;
  std::optional<pes::PeImage> exe_;
};

}  // namespace godot
