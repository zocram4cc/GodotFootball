// PES 2021's own settings, the SYSTEM00000000 beside its EDIT00000000 (docs/re/pes-re-system-save.md). Read only.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

#include "pes/saves/system_file.hpp"

namespace pes::saves {

// Where PES keeps the saves of the account that played last: the folder PES_SAVES names, else documents/KONAMI/<the game>/<account>/save.
// Empty without one. tools/pes21_import/make_state.py chooses the same.
inline std::filesystem::path PesSavesFolder(const std::filesystem::path& documents) {
  if (const char* wished = std::getenv("PES_SAVES")) return wished;
  std::filesystem::path newest;
  std::filesystem::file_time_type when = std::filesystem::file_time_type::min();
  std::error_code none;
  for (const auto& account : std::filesystem::directory_iterator(documents / "KONAMI" / "eFootball PES 2021 SEASON UPDATE", none)) {
    const auto folder = account.path() / "save";
    const auto written = std::filesystem::last_write_time(folder / "SYSTEM00000000", none);
    if (!none && written > when) newest = folder, when = written;
  }
  return newest;
}

// A new system.conf with the settings of this SYSTEM save, and `from`, where it lay, in a line of its own. What the save leaves to PES
// is left at the new file's own. Nothing, and `why` in a few words, for a file that is not a PES 2021 SYSTEM save this reader knows.
std::optional<SystemFile> NewFromPesSystem(std::span<const uint8_t> save, std::string_view from, std::string* why);

}  // namespace pes::saves
