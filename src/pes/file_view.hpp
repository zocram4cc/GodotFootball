#pragma once

#include <cstdint>
#include <memory>
#include <span>

namespace pes {

// Bytes of one of the game's files, and what keeps them where they are.
struct FileView {
  std::shared_ptr<const void> keep;
  std::span<const uint8_t> bytes;
};

}  // namespace pes
