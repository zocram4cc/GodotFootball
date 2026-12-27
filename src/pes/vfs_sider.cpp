// sider's live layer over the game's archives, as far as it decides which file PES opens: its cpk.root folders and the Lua modules
// netblock.lua and GameplayLoader.lua, read out of their source.
#include "pes/vfs.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <regex>
#include <sstream>

#include "os/file.hpp"
#include "pes/vfs_text.hpp"

namespace fs = std::filesystem;

namespace pes {
namespace {

const std::regex WINDOWS_ABSOLUTE(R"(^[A-Za-z]:)");

// A module that registers for one of the events that decide which file the
// game opens (commented-out registrations do not count).
const std::regex LIVECPK_EVENT(R"RE(register\(\s*"livecpk_(make_key|get_filepath|rewrite)")RE");
const std::regex LUA_LINE_COMMENT(R"(--[^\n]*)");

// The value of a Lua string literal: "\\" is one backslash.
std::string LuaUnescape(const std::string& lit) {
  std::string out;
  for (size_t i = 0; i < lit.size(); ++i) out.push_back(lit[i] == '\\' && i + 1 < lit.size() ? lit[++i] : lit[i]);
  return out;
}

// `local <name> = "<literal>"` in a module's source.
std::optional<std::string> LuaStringVar(const std::string& src, const std::string& name) {
  std::smatch m;
  const std::regex re("\\blocal\\s+" + name + R"RE(\s*=\s*"((?:[^"\\]|\\.)*)")RE");
  if (!std::regex_search(src, m, re)) return std::nullopt;
  return LuaUnescape(m[1]);
}

// ".\\content\\netblock\\" -> "content/netblock", relative to the install root.
std::string SiderRelDir(std::string s) {
  std::replace(s.begin(), s.end(), '\\', '/');
  if (s.starts_with("./")) s.erase(0, 2);
  while (s.ends_with('/')) s.pop_back();
  return s;
}

// The `string.match(filename, "<pattern>")` calls inside `function isGameplayFile`
// of GameplayLoader.lua, as case-insensitive regexes (disk names carry their own
// case). Lua patterns here are literals with '.' as the wildcard; any other Lua
// magic character makes the whole list unreadable (nullopt).
// ponytail: case-insensitive where Lua's match is case-sensitive; PES asks for
// these paths in the case the files are stored in, so it only differs for a mod
// that ships a differently-cased twin. Upgrade: match on the requested name.
std::optional<std::vector<std::regex>> GameplayFilePatterns(const std::string& src) {
  const auto fn = src.find("function isGameplayFile");
  if (fn == std::string::npos) return std::nullopt;
  const auto end = src.find("\nend", fn);
  const std::string body = src.substr(fn, end == std::string::npos ? std::string::npos : end - fn);
  const std::regex call(R"RE(string\.match\(\s*filename\s*,\s*"((?:[^"\\]|\\.)*)"\s*\))RE");
  std::vector<std::regex> out;
  for (auto it = std::sregex_iterator(body.begin(), body.end(), call); it != std::sregex_iterator(); ++it) {
    std::string re;
    for (char c : LuaUnescape((*it)[1])) {
      if (std::strchr("%^$()[]*+-?", c)) return std::nullopt;
      if (c != '.' && c != '_' && !std::isalnum(static_cast<unsigned char>(c))) re.push_back('\\');
      re.push_back(c);
    }
    out.emplace_back(re, std::regex::icase);
  }
  if (out.empty()) return std::nullopt;
  return out;
}

std::string Trim(std::string s) {
  const char* ws = " \t\r\n";
  s.erase(0, s.find_first_not_of(ws));
  s.erase(s.find_last_not_of(ws) + 1);
  return s;
}

// GameplayLoader's init(): the list is "No Mod" + one line per mod.
std::vector<std::string> GameplayMods(const fs::path& base) {
  std::vector<std::string> mods{"No Mod"};
  if (const auto csv = Slurp(base / "gameplay-mods.csv")) {
    for (const std::string& l : Lines(*csv)) {
      if (l.starts_with('#')) continue;
      // Lua: l:split(";") keeps the non-empty runs; a line with exactly one is a mod name.
      std::vector<std::string> fields;
      std::istringstream parts(l);
      for (std::string f; std::getline(parts, f, ';');)
        if (!f.empty()) fields.push_back(f);
      if (fields.size() == 1) mods.push_back(fields[0]);
    }
  }
  return mods;
}

// What sider.ini asks for. Later settings override earlier ones; livecpk.enabled gates everything (it installs the hooks), Lua
// modules also need lua.enabled.
struct SiderIni {
  std::vector<std::string> roots, modules;
  bool livecpk = false, lua = false;
};
SiderIni ReadSiderIni(const fs::path& path) {
  SiderIni out;
  if (auto ini = Slurp(path)) {
    for (std::string line : Lines(*ini)) {
      line = Trim(line.substr(0, line.find(';')));
      const auto eq = line.find('=');
      if (eq == std::string::npos) continue;
      const std::string key = Trim(line.substr(0, eq));
      std::string value = Trim(line.substr(eq + 1));
      if (key == "livecpk.enabled") out.livecpk = value == "1";
      if (key == "lua.enabled") out.lua = value == "1";
      if (key != "cpk.root" && key != "lua.module") continue;
      value.erase(std::remove(value.begin(), value.end(), '"'), value.end());
      (key == "cpk.root" ? out.roots : out.modules).push_back(value);
    }
  }
  return out;
}

}  // namespace

bool PesVfs::MountSider(const VfsOptions& options, std::string* error) {
  const SiderIni ini = ReadSiderIni(os::PathOf(root_) / "sider.ini");
  if (!ini.livecpk) return true;
  MountCpkRoots(ini.roots);
  // The Lua modules are asked before the roots (sider have_content, then have_live_file).
  return !ini.lua || MountModules(ini.modules, options, error);
}

// sider's cpk.root folders: the first listed root that has the file wins, so mount in reverse.
void PesVfs::MountCpkRoots(const std::vector<std::string>& roots) {
  const fs::path rootPath = os::PathOf(root_);
  for (auto it = roots.rbegin(); it != roots.rend(); ++it) {
    std::string r = *it;
    if (std::regex_search(r, WINDOWS_ABSOLUTE)) {
      report_ += "sider root is an absolute Windows path, skipped\n";
      continue;
    }
    std::replace(r.begin(), r.end(), '\\', '/');
    const fs::path dir = (rootPath / r).lexically_normal();
    if (fs::is_directory(dir)) MountLooseRoot(os::Utf8Of(dir));
    else report_ += "sider root " + r + "  absent\n";
  }
}

bool PesVfs::MountGameplayLoader(const std::string& src, const std::string& label, const VfsOptions& options, std::string* error) {
  const fs::path rootPath = os::PathOf(root_);
  const auto content = LuaStringVar(src, "contentPath");
  const auto patterns = GameplayFilePatterns(src);
  if (!content || !patterns) {
    report_ += label + "  UNMODELLED: contentPath or isGameplayFile not readable\n";
    return true;
  }
  const fs::path base = rootPath / SiderRelDir(*content);
  const std::vector<std::string> mods = GameplayMods(base);
  const auto listed = [&](const std::string& mod) { return std::find(mods.begin(), mods.end(), mod) != mods.end(); };
  if (options.gameplayMod && !listed(*options.gameplayMod)) {
    *error = "gameplay mod \"" + *options.gameplayMod + "\" is not in " + (base / "gameplay-mods.csv").string();
    return false;
  }
  // Unnamed = "No Mod" (stock PES): config.ini's favorite is the loader's own boot state, not a GF input.
  gameplayMod_ = options.gameplayMod.value_or("No Mod");
  if (gameplayMod_ == "No Mod") {
    report_ += label + "  No Mod selected\n";
    return true;
  }
  const fs::path dir = base / gameplayMod_;
  if (!fs::is_directory(dir)) {
    report_ += label + "  mod folder " + gameplayMod_ + " absent\n";
    return true;
  }
  // livecpk_make_key keys only the files isGameplayFile accepts; the match is on the backslash path.
  MountLooseRoot(os::Utf8Of(dir), [&](const std::string& rel) {
    std::string win = rel;
    std::replace(win.begin(), win.end(), '/', '\\');
    return std::any_of(patterns->begin(), patterns->end(), [&](const std::regex& p) { return std::regex_search(win, p); });
  }, label + " (" + gameplayMod_ + ")");
  return true;
}

// netblock.lua keys by the requested name: it serves content_root/<name> when that file exists.
void PesVfs::MountNetblock(const std::string& src, const std::string& label) {
  const fs::path rootPath = os::PathOf(root_);
  const auto dir = LuaStringVar(src, "content_root");
  if (dir && fs::is_directory(rootPath / SiderRelDir(*dir))) MountLooseRoot(os::Utf8Of(rootPath / SiderRelDir(*dir)), {}, label);
  else report_ += label + "  content folder not found\n";
}

bool PesVfs::MountModules(const std::vector<std::string>& modules, const VfsOptions& options, std::string* error) {
  const fs::path rootPath = os::PathOf(root_);
  // sider asks the modules in listed order and takes the first file that exists: mount in reverse.
  for (auto it = modules.rbegin(); it != modules.rend(); ++it) {
    const std::string& name = *it;
    const auto raw = Slurp(rootPath / "modules" / name);
    if (!raw) {
      report_ += "module " + name + "  absent\n";
      continue;
    }
    const std::string src = std::regex_replace(*raw, LUA_LINE_COMMENT, "");
    const std::string label = "module " + name;
    if (name == "netblock.lua") {
      MountNetblock(src, label);
    } else if (name == "GameplayLoader.lua") {
      if (!MountGameplayLoader(src, label, options, error)) return false;
    } else if (std::regex_search(src, LIVECPK_EVENT)) {
      report_ += label + "  UNMODELLED: registers livecpk events\n";
    }
  }
  return true;
}

}  // namespace pes
