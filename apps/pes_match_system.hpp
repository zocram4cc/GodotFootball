// What the layer has no model of: the C runtime, Windows and the C++ library, as far as PES calls them, and the functions of
// PES's own that are written out by hand for this program.
#pragma once
#include <cstdint>
#include <string_view>

#include "pes_dispatch.hpp"

// Binds the program's import tables (pes_match_program.hpp) to the models below; to be run before the first call of PES's.
void BindRuntime();
// The name of the import `va` stands for; empty for any other address.
std::string_view ImportName(uint64_t va);
// The model for the system function at `va`; nullptr when there is none.
void (*RuntimeModel(uint64_t va))(PesState&);
// Makes PES's random generator anew from g_seed.
// Does the layer itself hold the function at `va`?
bool LayerHolds(uint64_t va);
