#pragma once
#include <cstdint>

#include "pes_state.hpp"

// Development builds only (PES_EMULATE). A function that runs PES's code at va, which the layer lacks, in a CPU emulator on this process's
// memory; to be called right away. Code that `held` knows runs in C++ even then. Every address entered that way is appended to the file PES_FOUND
// names: the seeds for the next library. nullptr when va is not in PES's code.
void (*PesEmulate(uint64_t va, void (*(*held)(uint64_t))(PesState&)))(PesState&);
