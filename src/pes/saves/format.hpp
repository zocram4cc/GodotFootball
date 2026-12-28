#pragma once

// What every file of our own EDIT and SYSTEM begins with: the version of the format and what kind of file it is. This is the one place
// that knows the versions. When the format changes, the old reader stays as a converter to the new one.

#include <string>
#include <string_view>

namespace pes::saves {

inline constexpr std::string_view kFormatVersion = "v1alpha1";

inline std::string FileHeader(std::string_view kind) {
  return "version  " + std::string(kFormatVersion) + "\nkind     " + std::string(kind) + "\n";
}

// What is wrong with a file whose first two lines say `version` and `kind` (empty when a line is missing) where one of `wanted` is read;
// empty when nothing is.
inline std::string HeaderMistake(std::string_view version, std::string_view kind, std::string_view wanted) {
  const std::string reads = "this game reads version " + std::string(kFormatVersion) + ", kind " + std::string(wanted);
  if (version.empty()) return "the file does not begin with 'version " + std::string(kFormatVersion) + "'; " + reads;
  if (version != kFormatVersion) return "the file is of version '" + std::string(version) + "'; " + reads;
  if (kind.empty()) return "the second line is not 'kind " + std::string(wanted) + "'; " + reads;
  if (kind != wanted) return "the file is of kind '" + std::string(kind) + "'; " + reads;
  return "";
}

}  // namespace pes::saves
