// PES's float to integer conversion where a C++ cast is not the same thing.
#pragma once

#include <xmmintrin.h>

#include <cstdint>

namespace pes {

// cvttss2si to 32 bits: 0x80000000 for a NaN or what does not fit. (PES's other way, to 64 bits and then cut, is uint32_t(int64_t(x)).)
inline int32_t Cvtt32(float x) { return _mm_cvttss_si32(_mm_set_ss(x)); }

}  // namespace pes
