// Runs ParseOldModel over every .model under folders and .cpk files (.cpk inside .cpk too), and counts what comes out:
//   pes_old_model_check [--pes21 ROOT] [--dump DIR] PATH...
// A model gets every .mtl of its folder (the game takes the one its XML names, so a few meshes it hides count as drawn
// here). With --pes21 it is posed by the install's skeletons and the vertices that moved are measured. With --dump each
// model is written as DIR/<n>.model with what was read of all its meshes as DIR/<n>.json, for
// tools/dev/compare_old_models.py.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "pes/cpk.hpp"
#include "pes/fpk.hpp"
#include "pes/inflate.hpp"
#include "pes/old_model/model_file.hpp"
#include "pes/old_model/old_model.hpp"
#include "pes/uniform.hpp"
#include "pes/vfs.hpp"

namespace fs = std::filesystem;

namespace {

using Bytes = std::vector<uint8_t>;


struct Totals {
  int files = 0, parsed = 0, meshes = 0, reposed = 0;
  int leftOut = 0, leftOutModels = 0;  // meshes without faces or whose material no .mtl of the folder holds
  size_t vertices = 0, triangles = 0;
  double farthest = 0;
  std::string farthestModel;
  std::map<std::string, std::vector<std::string>> failures;  // cause -> models
  std::map<std::string, int> foreignBones;                   // name -> models that carry it
};

struct Run {
  std::vector<pes::SklBone> pose;
  std::string dump;
  Totals totals;
};

std::string Lower(std::string s) {
  for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

void Json(std::ofstream& out, const std::string& s) {
  out << '"';
  for (const char c : s) {
    if (c == '"' || c == '\\') out << '\\';
    out << c;
  }
  out << '"';
}

template <typename T, typename F>
void List(std::ofstream& out, const char* name, const std::vector<T>& values, F one) {
  out << '"' << name << "\":[";
  for (size_t i = 0; i < values.size(); ++i) {
    if (i) out << ',';
    one(values[i]);
  }
  out << ']';
}

void Dump(const std::string& path, const pes::Fmdl& model) {
  std::ofstream out(path);
  out.precision(9);
  const auto v3 = [&](const pes::Vec3& v) { out << '[' << v.x << ',' << v.y << ',' << v.z << ']'; };
  out << '{';
  List(out, "bones", model.bones, [&](const pes::FmdlBone& b) {
    out << "{\"name\":";
    Json(out, b.name);
    out << ",\"pos\":";
    v3(b.worldPos);
    out << '}';
  });
  out << ',';
  List(out, "meshes", model.meshes, [&](const pes::FmdlMesh& m) {
    out << "{\"material\":";
    Json(out, model.materials[size_t(m.materialIndex)].name);
    out << ',';
    List(out, "group", m.boneGroup, [&](int b) { out << b; });
    out << ',';
    List(out, "pos", m.pos, v3);
    out << ',';
    List(out, "nrm", m.nrm, v3);
    out << ',';
    List(out, "uv0", m.uv0, [&](const pes::Vec2& v) { out << '[' << v.x << ',' << v.y << ']'; });
    out << ',';
    List(out, "joints", m.joints, [&](const std::array<uint16_t, 4>& j) { out << '[' << j[0] << ',' << j[1] << ',' << j[2] << ',' << j[3] << ']'; });
    out << ',';
    List(out, "weights", m.weights, [&](const pes::Vec4& w) { out << '[' << w.x << ',' << w.y << ',' << w.z << ',' << w.w << ']'; });
    out << ',';
    List(out, "indices", m.indices, [&](uint32_t i) { out << i; });
    out << '}';
  });
  out << "}\n";
}

void Check(Run& run, const std::string& name, const Bytes& model, const Bytes& mtl) {
  Totals& t = run.totals;
  ++t.files;
  std::string error;
  const auto posed = pes::ParseOldModel(model, mtl, run.pose, &error);
  if (!posed) {
    t.failures[error].push_back(name);
    return;
  }
  ++t.parsed;
  t.meshes += int(posed->meshes.size());
  const auto plain = pes::UnwrapWesys(model, ".model", &error);
  const auto file = plain ? pes::oldmodel::ReadModelFile(*plain, &error) : std::nullopt;
  if (const int gone = file ? int(file->meshes.size() - posed->meshes.size()) : 0; gone) t.leftOut += gone, ++t.leftOutModels;
  for (const pes::FmdlMesh& m : posed->meshes) t.vertices += m.pos.size(), t.triangles += m.indices.size() / 3;
  std::set<std::string> foreign;
  if (!run.pose.empty()) {
    for (const pes::FmdlBone& b : posed->bones)
      if (std::none_of(run.pose.begin(), run.pose.end(), [&](const pes::SklBone& p) { return p.name == b.name; }) &&
          !b.name.starts_with("skf_"))
        foreign.insert(b.name);
    const auto asMade = pes::ParseOldModel(model, mtl, {}, &error);
    double far = 0;
    for (size_t m = 0; asMade && m < posed->meshes.size(); ++m)
      for (size_t v = 0; v < posed->meshes[m].pos.size(); ++v) {
        const pes::Vec3 &a = posed->meshes[m].pos[v], &b = asMade->meshes[m].pos[v];
        far = std::max(far, double(std::hypot(a.x - b.x, a.y - b.y, a.z - b.z)));
      }
    if (far > 0) {
      ++t.reposed;
      std::printf("re-posed by up to %.2f cm: %s\n", far * 100, name.c_str());
    }
    if (far > t.farthest) t.farthest = far, t.farthestModel = name;
  }
  for (const std::string& b : foreign) ++t.foreignBones[b];
  if (!run.dump.empty() && file) {
    // The comparison is of what the .model holds, so every material it names is given one.
    std::string all = "<materialset>";
    for (const std::string& m : file->materials) all += "<material name=\"" + m + "\" shader=\"Basic_C\"/>";
    all += "</materialset>";
    const auto whole = pes::ParseOldModel(model, Bytes(all.begin(), all.end()), run.pose, &error);
    if (!whole) return;
    const std::string stem = run.dump + "/" + std::to_string(t.parsed);
    std::ofstream(stem + ".model", std::ios::binary).write(reinterpret_cast<const char*>(model.data()), std::streamsize(model.size()));
    Dump(stem + ".json", *whole);
  }
}

// What a folder without an .mtl gives: its models are read, and none of their meshes drawn.
Bytes NoMaterials() {
  constexpr std::string_view EMPTY = "<materialset></materialset>";
  return {EMPTY.begin(), EMPTY.end()};
}

// The .mtl of one folder, one after the other: materials are found by name.
void Append(Bytes& all, const Bytes& mtl) {
  std::string error;
  if (const auto plain = pes::UnwrapWesys(mtl, ".mtl", &error)) all.insert(all.end(), plain->begin(), plain->end());
}

Bytes ReadFile(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void Folder(Run& run, const fs::path& root) {
  std::map<fs::path, std::pair<std::vector<fs::path>, std::vector<fs::path>>> folders;  // models, materials
  for (const auto& entry : fs::recursive_directory_iterator(root)) {
    const std::string ext = Lower(entry.path().extension().string());
    if (ext == ".model") folders[entry.path().parent_path()].first.push_back(entry.path());
    if (ext == ".mtl") folders[entry.path().parent_path()].second.push_back(entry.path());
  }
  for (auto& [folder, files] : folders) {
    std::sort(files.first.begin(), files.first.end());
    std::sort(files.second.begin(), files.second.end());
    Bytes mtl = NoMaterials();
    for (const fs::path& m : files.second) Append(mtl, ReadFile(m));
    for (const fs::path& m : files.first) Check(run, m.string(), ReadFile(m), mtl);
  }
}

bool Archive(Run& run, const std::string& path, const std::string& label, uint64_t at, uint64_t length) {
  pes::CpkArchive cpk;
  std::string error;
  if (!cpk.Open(path, &error, at, length)) {
    std::fprintf(stderr, "%s: %s\n", label.c_str(), error.c_str());
    return false;
  }
  std::map<std::string, std::pair<std::vector<const pes::CpkEntry*>, std::vector<const pes::CpkEntry*>>> folders;
  bool ok = true;
  for (const pes::CpkEntry& e : cpk.Entries()) {
    const std::string lower = Lower(e.path);
    const std::string folder = e.path.substr(0, e.path.find_last_of('/') + 1);
    if (lower.ends_with(".cpk")) ok &= Archive(run, path, label + "!" + e.path, e.offset, e.size);
    if (lower.ends_with(".model")) folders[folder].first.push_back(&e);
    if (lower.ends_with(".mtl")) folders[folder].second.push_back(&e);
  }
  for (const auto& [folder, files] : folders) {
    Bytes mtl = NoMaterials();
    for (const pes::CpkEntry* m : files.second)
      if (const auto data = cpk.Read(*m, &error)) Append(mtl, *data);
    for (const pes::CpkEntry* m : files.first) {
      const auto data = cpk.Read(*m, &error);
      if (data) Check(run, label + "!" + m->path, *data, mtl);
      else ok = false, std::fprintf(stderr, "%s!%s: %s\n", label.c_str(), m->path.c_str(), error.c_str());
    }
  }
  return ok;
}

bool Pose(const std::string& root, std::vector<pes::SklBone>& pose, std::string* error) {
  pes::PesVfs vfs;
  if (!vfs.Mount(root, error)) return false;
  const auto package = vfs.Read(pes::kCommonPackagePath, error);
  if (!package) return false;
  const auto fpk = pes::FpkArchive::Parse(*package, error);
  if (!fpk) return false;
  for (const char* name : {"/body.skl", "/hand_l.skl", "/hand_r.skl"})
    for (const pes::FpkEntry& e : fpk->entries)
      if (("/" + e.path).ends_with(name)) {
        const auto bones = pes::ParseSkl(std::span(*package).subspan(e.offset, e.size), error);
        if (!bones) return false;
        pose.insert(pose.end(), bones->begin(), bones->end());
      }
  return !pose.empty();
}

}  // namespace

int main(int argc, char** argv) {
  Run run;
  std::vector<std::string> paths;
  std::string error;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--pes21" && i + 1 < argc) {
      if (!Pose(argv[++i], run.pose, &error)) {
        std::fprintf(stderr, "no PES21 skeletons: %s\n", error.c_str());
        return 2;
      }
    } else if (arg == "--dump" && i + 1 < argc) {
      run.dump = argv[++i];
      fs::create_directories(run.dump);
    } else {
      paths.push_back(arg);
    }
  }
  if (paths.empty()) {
    std::fprintf(stderr, "usage: pes_old_model_check [--pes21 ROOT] [--dump DIR] PATH...\n");
    return 2;
  }
  bool ok = true;
  for (const std::string& path : paths) {
    if (fs::is_directory(path)) Folder(run, path);
    else ok &= Archive(run, path, fs::path(path).filename().string(), 0, 0);
  }
  const Totals& t = run.totals;
  std::printf("%d .model files, %d parsed: %d meshes, %zu vertices, %zu triangles\n", t.files, t.parsed, t.meshes, t.vertices, t.triangles);
  std::printf("%d meshes of %d models left out: no faces, or no material in the folder's .mtl\n", t.leftOut, t.leftOutModels);
  if (!run.pose.empty()) {
    std::printf("%d re-posed, the farthest vertex by %.2f cm (%s)\n", t.reposed, t.farthest * 100, t.farthestModel.c_str());
    for (const auto& [name, count] : t.foreignBones) std::printf("bone PES21 has not: %s in %d models\n", name.c_str(), count);
  }
  for (const auto& [cause, models] : t.failures)
    std::printf("%zu failed: %s (first: %s)\n", models.size(), cause.c_str(), models.front().c_str());
  return ok && t.failures.empty() ? 0 : 1;
}
