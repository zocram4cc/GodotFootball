#include "pes/old_model/mtl.hpp"

#include <cctype>
#include <cstdlib>

namespace pes::oldmodel {
namespace {

// What a PES17 shader does. Every shader this does not list is lit, with a diffuse picture and whatever normal and
// specular maps it names.
enum class Look { LIT, SKIN, FACE, EYE, HAIR, SHAVEN, UNLIT, KIT, BOOTS };
struct ShaderLook {
  std::string_view shader;  // lower case: the install writes some in both cases
  Look look;
};
constexpr ShaderLook LOOKS[] = {
    {"skin", Look::SKIN},         {"skin_new", Look::SKIN},     {"wrinkle", Look::SKIN},
    {"wrinkle_face", Look::FACE}, {"wrinkle_face_montage", Look::FACE},
    {"eye", Look::EYE},           {"hair", Look::HAIR},         {"pony", Look::HAIR},
    {"hairtransfer", Look::HAIR}, {"hairshaven", Look::SHAVEN},
    {"constant", Look::UNLIT},    {"shadeless", Look::UNLIT},   {"sky", Look::UNLIT},
    {"bill", Look::UNLIT},        {"billmovie", Look::UNLIT},   {"billanalog", Look::UNLIT},
    {"digitalsignage", Look::UNLIT},
    {"render2dmodel", Look::UNLIT}, {"render2dmodelgauge", Look::UNLIT},
    {"shirt_nb", Look::KIT},      {"pants_nb", Look::KIT},      {"sleeve", Look::KIT},
    {"uniform", Look::KIT},       {"boots", Look::BOOTS},
};
constexpr std::string_view KIT_MATERIAL_PREFIX = "uni_";  // what the builder dresses with the team's kit

std::string Lower(std::string_view s) {
  std::string out(s);
  for (char& c : out) c = char(std::tolower(static_cast<unsigned char>(c)));
  return out;
}

Look LookOf(std::string_view shader) {
  const std::string name = Lower(shader);
  for (const ShaderLook& entry : LOOKS)
    if (entry.shader == name) return entry.look;
  return Look::LIT;
}

// PES21's technique that does what the PES17 shader does. A blended lit material goes over what lies under it, which
// PES21's opaque techniques do not: it takes the decal one.
const char* Technique(Look look, std::string_view material, bool blended) {
  switch (look) {
    case Look::SKIN: return "pes3DDF_Skin";
    case Look::FACE: return "pes3DDF_Skin_Face";
    case Look::EYE: return "pes3DDF_Eye";
    case Look::HAIR: return "pes3DDF_Hair2";
    case Look::SHAVEN: return "pes3DDC_Hair2";
    case Look::UNLIT: return "fox3DFW_ConstantSRGB_NDR";
    case Look::KIT:
      if (material.starts_with(KIT_MATERIAL_PREFIX)) return "pes3DDF_Uniform";
      break;
    case Look::BOOTS:
      if (!blended) return "pes3DDF_Boots";
      break;
    case Look::LIT: break;
  }
  return blended ? "fox3DDC_Blin" : "fox3DDF_Blin";
}

// PES21's name for a sampler; a sampler PES21 has no place for keeps the .mtl's.
std::string Role(const std::string& sampler, Look look) {
  if (sampler == "DiffuseMap") return "Base_Tex_SRGB";
  if (sampler == "NormalMap") return "NormalMap_Tex_NRM";
  // R specular, G roughness, as PES21 reads them. The boot shader's _sr maps keep their one channel in alpha, which
  // PES21's layout does not read.
  if (sampler == "SpecularMap" && look != Look::BOOTS) return "SpecularMap_Tex_LIN";
  return sampler;
}

struct Element {
  std::string_view name;
  std::vector<std::pair<std::string_view, std::string_view>> attributes;
  std::string_view Get(std::string_view key) const {
    for (const auto& [k, v] : attributes)
      if (k == key) return v;
    return {};
  }
};

bool IsSpace(char c) { return std::isspace(static_cast<unsigned char>(c)); }

// The next opening or self-closing tag from `at` on. The install's stadiums hold mismatched closing tags, so only
// opening tags are read. False at the end of the text; `broken` on a tag that does not close.
bool NextElement(std::string_view text, size_t& at, Element& out, bool& broken) {
  for (;;) {
    at = text.find('<', at);
    if (at == std::string_view::npos) return false;
    if (text.compare(at, 4, "<!--") == 0) {
      at = text.find("-->", at + 4);
      if (at == std::string_view::npos) break;
      continue;
    }
    if (at + 1 < text.size() && (text[at + 1] == '?' || text[at + 1] == '!' || text[at + 1] == '/')) {
      at = text.find('>', at);
      if (at == std::string_view::npos) break;
      continue;
    }
    size_t i = at + 1;
    const auto skipSpace = [&] {
      while (i < text.size() && IsSpace(text[i])) ++i;
    };
    const auto word = [&] {
      const size_t from = i;
      while (i < text.size() && !IsSpace(text[i]) && text[i] != '=' && text[i] != '/' && text[i] != '>') ++i;
      return text.substr(from, i - from);
    };
    out.name = word();
    out.attributes.clear();
    for (;;) {
      skipSpace();
      if (i < text.size() && text[i] == '/') ++i;
      if (i < text.size() && text[i] == '>') {
        at = i + 1;
        return true;
      }
      const std::string_view key = word();
      skipSpace();
      if (key.empty() || i >= text.size() || text[i] != '=') break;
      ++i;
      skipSpace();
      if (i >= text.size() || (text[i] != '"' && text[i] != '\'')) break;
      const size_t close = text.find(text[i], i + 1);
      if (close == std::string_view::npos) break;
      out.attributes.emplace_back(key, text.substr(i + 1, close - i - 1));
      i = close + 1;
    }
    break;
  }
  broken = true;
  return false;
}

float Number(std::string_view text) { return std::strtof(std::string(text).c_str(), nullptr); }

struct Source {
  std::string name, shader;
  std::vector<std::pair<std::string, std::string>> samplers, states;
  std::vector<std::pair<std::string, Vec4>> vectors;
  std::string_view State(std::string_view key) const {
    for (const auto& [k, v] : states)
      if (k == key) return v;
    return {};
  }
};

MtlMaterial Convert(Source&& source) {
  MtlMaterial out;
  const Look look = LookOf(source.shader);
  const bool blended = source.State("alphablend") == "1";
  out.material.technique = Technique(look, source.name, blended);
  out.material.params = std::move(source.vectors);
  if (const std::string_view twoSided = source.State("twosided"); !twoSided.empty() && twoSided != "0")
    out.alphaFlags |= FmdlMesh::TWO_SIDED;
  if (blended) {
    out.alphaFlags |= FmdlMesh::BLENDED;
    if (source.State("blendmode") == "1") out.alphaFlags |= 1;  // added to what lies behind
  }
  if (source.State("alphatest") == "1") {
    // Tested against PES21's one fixed reference. The material's own goes along, unused: OPEN what PES17 does with it.
    out.alphaFlags |= FmdlMesh::ALPHA_TESTED;
    out.shadowFlags |= FmdlMesh::FIXED_TEST;
    out.material.params.push_back({"AlphaRef", {Number(source.State("alpharef")) / 255.0f, 0, 0, 0}});
  }
  if (source.State("shadowcaster") == "0") out.shadowFlags |= FmdlMesh::CASTS_NO_SHADOW;
  for (auto& [sampler, path] : source.samplers) out.textures.emplace_back(Role(sampler, look), std::move(path));
  out.material.name = std::move(source.name);
  out.material.shader = std::move(source.shader);
  return out;
}

}  // namespace

std::optional<std::vector<MtlMaterial>> ReadMtl(std::string_view text, std::string* error) {
  std::vector<Source> sources;
  Element element;
  size_t at = 0;
  bool broken = false;
  while (NextElement(text, at, element, broken)) {
    if (element.name == "material") {
      sources.push_back({std::string(element.Get("name")), std::string(element.Get("shader")), {}, {}, {}});
      continue;
    }
    if (sources.empty()) continue;
    Source& material = sources.back();
    const std::string name(element.Get("name"));
    if (element.name == "sampler") {
      material.samplers.emplace_back(name, element.Get("path"));
    } else if (element.name == "state") {
      material.states.emplace_back(name, element.Get("value"));
    } else if (element.name == "vector") {
      material.vectors.push_back(
          {name, {Number(element.Get("x")), Number(element.Get("y")), Number(element.Get("z")), Number(element.Get("w"))}});
    }
  }
  // Every .mtl of the install that is not empty ends its set, so a cut one shows. A set without materials is how a
  // part is hidden.
  if (broken || (text.find("</materialset>") == std::string_view::npos && text.find("<materialset/>") == std::string_view::npos)) {
    *error = broken ? "a tag of the .mtl does not close" : "not a .mtl, or one cut short";
    return std::nullopt;
  }
  std::vector<MtlMaterial> out;
  out.reserve(sources.size());
  for (Source& source : sources) out.push_back(Convert(std::move(source)));
  return out;
}

}  // namespace pes::oldmodel
