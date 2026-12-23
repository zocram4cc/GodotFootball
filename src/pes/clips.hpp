#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "pes/mtar.hpp"
#include "pes/vfs.hpp"

namespace pes {

// The dt13 body animation archives, body_anime_file0..9.mtar: their count and the VFS path of archive `index`.
inline constexpr int kBodyArchiveCount = 10;
std::string BodyArchivePath(int index);

// "0x%08x" parses as a hash; anything else is a clip name, hashed with StrCode32.
uint32_t ClipId(std::string_view nameOrHash);

// The dt13 body archives (body_anime_file0..9.mtar), each read and parsed once, when a search first gets to it. For more than one clip:
// FindBodyClip reads every archive up to the clip again on each call. The VFS must outlive it.
class BodyClips {
 public:
  explicit BodyClips(const PesVfs& vfs) : vfs_(vfs) {}
  std::optional<std::vector<uint8_t>> Find(uint32_t hash, std::string* error);

 private:
  struct Archive { std::vector<uint8_t> bytes; Mtar mtar; };
  const PesVfs& vfs_;
  std::vector<Archive> archives_;
};

// The .gani bytes of the body clip with this StrCode32, searched across the
// dt13 body archives (body_anime_file0..9.mtar).
std::optional<std::vector<uint8_t>> FindBodyClip(const PesVfs& vfs, uint32_t hash, std::string* error);

}  // namespace pes
