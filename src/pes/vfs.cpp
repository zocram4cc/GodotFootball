// The install's files as PES resolves them: the cpks of Data/ and download/, later ones over earlier ones. sider's live layer: vfs_sider.cpp.
#include "pes/vfs.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <regex>
#include <tuple>

#include "os/file.hpp"
#include "pes/vfs_text.hpp"

namespace fs = std::filesystem;

namespace pes {
namespace {

// DpFileList.bin: u32 0, u32 count, 8 bytes pad, then 48-byte records whose
// first bytes are a NUL-terminated cpk name.
constexpr size_t DPFILELIST_COUNT_OFFSET = 4;
constexpr size_t DPFILELIST_RECORDS_OFFSET = 16;
constexpr size_t DPFILELIST_RECORD_BYTES = 48;
// Data/ archives; skips "*.bak", "* - Copia.cpk" and other leftovers.
const std::regex DATA_CPK_NAME(R"(^dt(\d\d)_[A-Za-z0-9_]+\.cpk$)");
}  // namespace

std::string PesVfs::Fold(const std::string& path) {
  std::string out;
  out.reserve(path.size());
  for (char c : path) out.push_back(c == '\\' ? '/' : char(std::tolower(static_cast<unsigned char>(c))));
  out.erase(0, out.find_first_not_of('/'));
  return out;
}

void PesVfs::Add(const std::string& path, Source source) { index_[Fold(path)] = source; }

void PesVfs::MountCpk(const std::string& file, const std::string& label) {
  CpkArchive cpk;
  std::string err;
  if (!cpk.Open(file, &err)) {
    report_ += label + "  FAILED: " + err + "\n";
    return;
  }
  const auto id = int32_t(archives_.size());
  for (uint32_t i = 0; i < cpk.Entries().size(); ++i) Add(cpk.Entries()[i].path, {id, i});
  report_ += label + "  " + std::to_string(cpk.Entries().size()) + " entries\n";
  // Whole cpks stored inside this one (Data/dt30_g4.cpk: Asset/model/bg/stNNN.cpk)
  // mount right after it, read in place: above their parent, below every later
  // mount, so download overrides still win (docs/re/pes-re-stadium-camera.md 1.1).
  std::vector<CpkEntry> nested;
  for (const auto& e : cpk.Entries())
    if (e.size == e.extractSize && Fold(e.path).ends_with(".cpk")) nested.push_back(e);
  archives_.push_back(std::move(cpk));
  for (const auto& e : nested) {
    CpkArchive inner;
    if (!inner.Open(file, &err, e.offset, e.size)) {
      report_ += label + " > " + e.path + "  FAILED: " + err + "\n";
      continue;
    }
    const auto innerId = int32_t(archives_.size());
    for (uint32_t i = 0; i < inner.Entries().size(); ++i) Add(inner.Entries()[i].path, {innerId, i});
    report_ += label + " > " + e.path + "  " + std::to_string(inner.Entries().size()) + " entries\n";
    archives_.push_back(std::move(inner));
  }
}

void PesVfs::MountLooseRoot(const std::string& dir, const std::function<bool(const std::string&)>& accept,
                            const std::string& label) {
  const auto rootId = uint32_t(looseRoots_.size());
  looseRoots_.push_back(dir);
  size_t count = 0;
  std::error_code ec;
  for (auto it = fs::recursive_directory_iterator(os::PathOf(dir), ec); !ec && it != fs::recursive_directory_iterator();
       it.increment(ec)) {
    if (!it->is_regular_file()) continue;
    const std::string rel = os::Utf8Of(fs::relative(it->path(), os::PathOf(dir)).generic_u8string());
    if (accept && !accept(rel)) continue;
    Add(rel, {LOOSE, uint32_t(loose_.size())});
    loose_.push_back(rel);
    looseRootOf_.push_back(rootId);
    ++count;
  }
  report_ += label + " " + os::Utf8Of(fs::relative(os::PathOf(dir), os::PathOf(root_)).generic_u8string()) + "  " + std::to_string(count) + " files\n";
}

// Data/: by number, then the _4K_ variant after its base so 4K wins, then name.
void PesVfs::MountData() {
  const fs::path rootPath = os::PathOf(root_);
  std::vector<std::tuple<int, bool, std::string>> data;
  for (const auto& e : fs::directory_iterator(rootPath / "Data")) {
    const std::string name = e.path().filename().string();
    std::smatch m;
    if (e.is_regular_file() && std::regex_match(name, m, DATA_CPK_NAME))
      data.emplace_back(std::stoi(m[1]), name.find("_4K_") != std::string::npos, name);
  }
  std::sort(data.begin(), data.end());
  for (const auto& [num, is4k, name] : data) MountCpk(os::Utf8Of(rootPath / "Data" / name), "data " + name);
}

// download/ in DpFileList.bin order.
void PesVfs::MountDownload() {
  const fs::path rootPath = os::PathOf(root_);
  const fs::path dl = rootPath / "download";
  if (auto list = Slurp(dl / "DpFileList.bin");
      list && list->size() >= DPFILELIST_RECORDS_OFFSET) {
    uint32_t count;
    std::memcpy(&count, list->data() + DPFILELIST_COUNT_OFFSET, 4);
    for (uint32_t i = 0; i < count; ++i) {
      const size_t at = DPFILELIST_RECORDS_OFFSET + size_t(i) * DPFILELIST_RECORD_BYTES;
      if (at + DPFILELIST_RECORD_BYTES > list->size()) {
        report_ += "download DpFileList.bin truncated at record " + std::to_string(i) + "\n";
        break;
      }
      const std::string name(list->c_str() + at, strnlen(list->c_str() + at, DPFILELIST_RECORD_BYTES));
      if (fs::is_regular_file(dl / name)) MountCpk(os::Utf8Of(dl / name), "download " + name);
      else report_ += "download " + name + "  listed but absent\n";
    }
  } else {
    report_ += "download  no DpFileList.bin, skipped\n";
  }
}

bool PesVfs::Mount(const std::string& root, std::string* error, const VfsOptions& options) {
  root_ = root;
  if (options.gameplayMod && !options.sider) {
    *error = "gameplayMod needs VfsOptions::sider: GameplayLoader.lua is a sider module";
    return false;
  }
  const fs::path rootPath = os::PathOf(root);
  if (!fs::is_directory(rootPath / "Data")) {
    *error = "no Data/ folder under the PES21 root";
    return false;
  }

  MountData();
  MountDownload();
  // sider's live layer, opt-in. Without it GF resolves the game's own cpks alone, as stock PES does.
  if (!options.sider)
    report_ += "sider  not mounted: stock PES (VfsOptions::sider opts in)\n";
  else if (!MountSider(options, error))
    return false;
  report_ += "total " + std::to_string(index_.size()) + " unique paths\n";
  return true;
}

bool PesVfs::Exists(const std::string& path) const { return index_.count(Fold(path)) != 0; }

std::optional<uint64_t> PesVfs::Size(const std::string& path) const {
  auto it = index_.find(Fold(path));
  if (it == index_.end()) return std::nullopt;
  const Source& s = it->second;
  if (s.archive != LOOSE) return archives_[s.archive].Entries()[s.entry].extractSize;
  std::error_code ec;
  const auto size = fs::file_size(os::PathOf(looseRoots_[looseRootOf_[s.entry]]) / os::PathOf(loose_[s.entry]), ec);
  return ec ? std::nullopt : std::optional<uint64_t>(size);
}

const std::string& PesVfs::OriginalPath(const Source& s) const {
  return s.archive == LOOSE ? loose_[s.entry] : archives_[s.archive].Entries()[s.entry].path;
}

std::optional<std::vector<uint8_t>> PesVfs::Read(const std::string& path, std::string* error) const {
  auto it = index_.find(Fold(path));
  if (it == index_.end()) {
    *error = "not in PES VFS: " + path;
    return std::nullopt;
  }
  const Source& s = it->second;
  if (s.archive != LOOSE) return archives_[s.archive].Read(archives_[s.archive].Entries()[s.entry], error);
  auto bytes = Slurp(os::PathOf(looseRoots_[looseRootOf_[s.entry]]) / os::PathOf(loose_[s.entry]));
  if (!bytes) {
    *error = "cannot read live file " + path;
    return std::nullopt;
  }
  return std::vector<uint8_t>(bytes->begin(), bytes->end());
}

std::optional<FileView> PesVfs::View(const std::string& path, std::string* error) const {
  if (const auto it = index_.find(Fold(path)); it != index_.end() && it->second.archive != LOOSE)
    return archives_[it->second.archive].View(archives_[it->second.archive].Entries()[it->second.entry], error);
  auto read = Read(path, error);
  if (!read) return std::nullopt;
  const auto bytes = std::make_shared<const std::vector<uint8_t>>(std::move(*read));
  return FileView{bytes, *bytes};
}

std::vector<std::string> PesVfs::List(const std::string& prefix) const {
  const std::string p = Fold(prefix);
  std::vector<std::string> out;
  for (const auto& [key, src] : index_)
    if (key.compare(0, p.size(), p) == 0) out.push_back(OriginalPath(src));
  std::sort(out.begin(), out.end());
  return out;
}

}  // namespace pes
