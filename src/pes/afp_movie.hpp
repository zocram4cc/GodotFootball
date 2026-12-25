// The movie reader as the container's reader calls it.
#pragma once

#include <cstdint>
#include <span>
#include <string>

#include "pes/afp.hpp"
#include "pes/afp_bytes.hpp"

namespace pes::afp {

// `scrambled`: the movie's bytes; `swaps`: which of them are words to turn round. Throws std::runtime_error.
Movie ReadMovie(const std::string& name, std::span<const uint8_t> scrambled, const Bytes& swaps);

}  // namespace pes::afp
