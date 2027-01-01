// The translated functions this module calls.
#pragma once
#include "../translated/pes_state.hpp"

#define PES_FUNCTIONS(X) \
  X(140A62690) X(140A48A10) X(14043C410) X(140474C40) X(140470D60) X(140A8F7C0) X(140A53DF0) X(140A90D80) X(140439E50) X(141E532D0) X(140A92D40) X(140A627E0) X(140A48A30) X(140A714E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS
