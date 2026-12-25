// What the layer has no model of: the C runtime, Windows and the C++ library, as far as PES calls them, and the functions of
// PES's own that are written out by hand for this program.
#pragma once
#include <cstdint>

#include "pes_dispatch.hpp"

// Reads which addresses the image's import slots hold; to be run before the first call of PES's.
void ReadRuntimeSlots(const char* image);
// The model for the system function at `va`; nullptr when there is none.
void (*RuntimeModel(uint64_t va))(PesState&);
// Makes PES's random generator anew from g_seed.
void SeedProgram();
// Does the layer itself hold the function at `va`?
bool LayerHolds(uint64_t va);
