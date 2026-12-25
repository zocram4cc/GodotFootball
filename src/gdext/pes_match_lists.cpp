#include "gdext/pes_match_lists.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

namespace {

constexpr char kExe[] = "/PES2021.exe";
constexpr char kTexts[] = "eng/string/all.str";  // ponytail: English, as the leagues' names; PES has a folder like it for each language

template <class T>
TypedArray<Dictionary> Named(const std::vector<T>& from) {
  TypedArray<Dictionary> out;
  for (const T& one : from) {
    Dictionary d;
    d["number"] = one.id;
    d["name"] = ToGd(one.name);
    out.push_back(d);
  }
  return out;
}

}  // namespace

void PesMatchLists::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "library"), &PesMatchLists::open);
  ClassDB::bind_method(D_METHOD("balls"), &PesMatchLists::balls);
  ClassDB::bind_method(D_METHOD("stadiums"), &PesMatchLists::stadiums);
  ClassDB::bind_method(D_METHOD("leagues"), &PesMatchLists::leagues);
  ClassDB::bind_method(D_METHOD("text", "number"), &PesMatchLists::text);
  ClassDB::bind_method(D_METHOD("words", "address", "count"), &PesMatchLists::words);
}

Error PesMatchLists::open(const Ref<PesLibrary>& library) {
  std::string why;
  auto lists = pes::ReadMatchLists(library->vfs(), &why);
  const auto file = lists ? library->vfs().Read(kTexts, &why) : std::nullopt;
  auto texts = file ? pes::MenuTexts::Parse(*file) : std::nullopt;
  if (file && !texts) why = std::string(kTexts) + " is cut off";
  exe_ = texts ? pes::PeImage::Open(library->vfs().Root() + kExe, &why) : std::nullopt;
  if (!exe_) {
    UtilityFunctions::push_error("PesMatchLists: ", ToGd(why));
    return ERR_CANT_OPEN;
  }
  lists_ = std::move(*lists);
  texts_ = std::move(*texts);
  return OK;
}

TypedArray<Dictionary> PesMatchLists::balls() const { return Named(lists_.balls); }
TypedArray<Dictionary> PesMatchLists::stadiums() const { return Named(lists_.stadiums); }

TypedArray<Dictionary> PesMatchLists::leagues() const {
  TypedArray<Dictionary> out;
  for (const pes::ListedLeague& league : lists_.leagues) {
    PackedInt32Array teams;
    for (uint32_t team : league.teams) teams.push_back(int32_t(team));
    Dictionary d;
    d["competition"] = league.competition;
    d["flag"] = league.flag;
    d["name"] = ToGd(league.name);
    d["teams"] = teams;
    out.push_back(d);
  }
  return out;
}

String PesMatchLists::text(int number) const { return ToGd(texts_.Find(uint32_t(number))); }

PackedInt32Array PesMatchLists::words(int64_t address, int count) const {
  PackedInt32Array out;
  out.resize(count);
  if (!exe_ || !exe_->ReadVa(uint64_t(address), size_t(count) * sizeof(int32_t), reinterpret_cast<uint8_t*>(out.ptrw()))) return PackedInt32Array();
  return out;
}

}  // namespace godot
