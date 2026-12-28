// ParseOldModel on .model files built here (no game data): docs/re/pes-old-model.md is the layout.
#include <gtest/gtest.h>
#include <zlib.h>

#include <cmath>
#include <cstring>
#include <map>

#include "pes/old_model/old_model.hpp"

namespace {

using Bytes = std::vector<uint8_t>;

void Put(Bytes& b, uint32_t v) {
  for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i)));
}
void Put(Bytes& b, float v) {
  uint32_t u;
  std::memcpy(&u, &v, 4);
  Put(b, u);
}
void Patch(Bytes& b, size_t at, uint32_t v) {
  for (int i = 0; i < 4; ++i) b[at + i] = uint8_t(v >> (8 * i));
}
void Append(Bytes& b, const Bytes& more) { b.insert(b.end(), more.begin(), more.end()); }

struct TestBone {
  std::string name;
  pes::Vec3 at;  // its rest place; the rest rotation is the identity
};

struct TestVertex {
  pes::Vec3 pos, nrm{0, 0, 1}, tan{1, 0, 0};
  pes::Vec2 uv;
  std::array<uint8_t, 4> joints{};
  pes::Vec4 weights{1, 0, 0, 0};
};

struct TestMesh {
  int material = 0;
  std::vector<uint16_t> boneGroup;
  std::vector<TestVertex> vertices;
  std::vector<uint16_t> faces;
};

// {first record, count, record size}[, header]; the records follow.
Bytes Table(uint32_t count, uint32_t size, const Bytes& header = {}) {
  Bytes b;
  Put(b, uint32_t(12 + header.size()));
  Put(b, count);
  Put(b, size);
  Append(b, header);
  return b;
}

Bytes Names(const std::vector<std::string>& names) {
  Bytes b = Table(uint32_t(names.size()), 4);
  uint32_t at = uint32_t(12 + 4 * names.size());
  for (const std::string& n : names) {
    Put(b, at);
    at += uint32_t(n.size() + 1);
  }
  for (const std::string& n : names) b.insert(b.end(), n.c_str(), n.c_str() + n.size() + 1);
  return b;
}

Bytes BoneData(const std::vector<TestBone>& bones, const std::vector<TestMesh>& meshes) {
  const Bytes two = {2, 0, 0, 0};
  std::vector<Bytes> entries;
  Bytes matrices = Table(uint32_t(bones.size()), 12, two);
  const uint32_t first = uint32_t(16 + 12 * bones.size());
  for (size_t i = 0; i < bones.size(); ++i) Put(matrices, uint32_t(first + 48 * i)), Put(matrices, 7u), Put(matrices, 1u);
  for (const TestBone& bone : bones) {
    const float inverse[12] = {1, 0, 0, -bone.at.x, 0, 1, 0, -bone.at.y, 0, 0, 1, -bone.at.z};
    for (const float f : inverse) Put(matrices, f);
  }
  entries.push_back(matrices);
  for (const TestMesh& mesh : meshes) {
    Bytes group = Table(1, 12, two);
    Put(group, 28u), Put(group, 1u), Put(group, uint32_t(mesh.boneGroup.size()));
    for (const uint16_t b : mesh.boneGroup) group.push_back(uint8_t(b)), group.push_back(uint8_t(b >> 8));
    entries.push_back(group);
  }
  Bytes out = Table(uint32_t(entries.size()), 4);
  uint32_t at = uint32_t(12 + 4 * entries.size());
  for (const Bytes& e : entries) Put(out, at), at += uint32_t(e.size());
  for (const Bytes& e : entries) Append(out, e);
  return out;
}

// Offsets in the geometry section count from its start.
Bytes Geometry(const std::vector<TestMesh>& meshes) {
  Bytes out = Table(uint32_t(meshes.size()), 20);
  out.resize(12 + 20 * meshes.size());
  for (size_t m = 0; m < meshes.size(); ++m) {
    const std::vector<TestVertex>& v = meshes[m].vertices;
    const uint32_t count = uint32_t(v.size());
    const size_t vertexSet = out.size();
    Append(out, Table(1, 4));
    Put(out, uint32_t(vertexSet + 16));
    const std::pair<uint32_t, uint32_t> fields[] = {{2, 5}, {3, 5}, {15, 5}, {7, 4}, {18, 8}, {17, 6}};  // type, format
    Bytes table = Table(6, 20, Bytes(8, 0));
    const size_t dataAt = vertexSet + 16 + 20 + 6 * 20;
    Bytes data;
    for (const auto& [type, format] : fields) {
      Put(table, uint32_t(dataAt + data.size())), Put(table, type), Put(table, format), Put(table, count), Put(table, 0u);
      for (const TestVertex& x : v) {
        const auto three = [&](const pes::Vec3& p) { Put(data, p.x), Put(data, p.y), Put(data, p.z); };
        if (type == 2) three(x.pos);
        if (type == 3) three(x.nrm);
        if (type == 15) three(x.tan);
        if (type == 7) Put(data, x.uv.x), Put(data, x.uv.y);
        if (type == 18) data.insert(data.end(), x.joints.begin(), x.joints.end());
        if (type == 17) Put(data, x.weights.x), Put(data, x.weights.y), Put(data, x.weights.z), Put(data, x.weights.w);
      }
    }
    Append(out, table);
    Append(out, data);
    const size_t descriptor = out.size();
    Append(out, Table(1, 24));
    Put(out, uint32_t(descriptor + 36)), Put(out, 1u), Put(out, 1u), Put(out, uint32_t(meshes[m].faces.size())), Put(out, 0u), Put(out, 0u);
    for (const uint16_t i : meshes[m].faces) out.push_back(uint8_t(i)), out.push_back(uint8_t(i >> 8));
    const size_t record = 12 + 20 * m;
    Patch(out, record, 1), Patch(out, record + 4, uint32_t(vertexSet)), Patch(out, record + 8, uint32_t(descriptor));
  }
  return out;
}

Bytes Model(const std::vector<TestBone>& bones, const std::vector<std::string>& materials, const std::vector<TestMesh>& meshes) {
  std::vector<std::string> names;
  for (const TestBone& b : bones) names.push_back(b.name);
  Bytes section[11];
  section[0] = BoneData(bones, meshes);
  section[1] = Geometry(meshes);
  section[5] = Names(names);
  section[6] = Names(materials);
  for (const int i : {2, 3, 7, 8, 9, 10}) section[i] = Table(0, 0);

  Bytes out = {'M', 'O', 'D', 'E', 'L', 0, 0, 0};
  Put(out, 16u), Put(out, 19u << 16), Put(out, 9u), Put(out, 0u);
  Append(out, Table(11, 4));
  const size_t table = out.size();
  out.resize(table + 44);
  size_t at[11] = {};
  // The mesh section last: it names records of the others by their place.
  for (const int i : {0, 1, 2, 3, 5, 6, 7, 8, 9, 10}) at[i] = out.size(), Append(out, section[i]);
  at[4] = out.size();
  Bytes meshSection = Table(uint32_t(meshes.size()), 20);
  const size_t arrays = 12 + 20 * meshes.size();
  const uint32_t groupAt0 = 12 + 4 * uint32_t(1 + meshes.size()) + uint32_t(16 + 60 * bones.size());  // in section 0
  uint32_t groupAt = groupAt0;
  Bytes groups;
  for (size_t m = 0; m < meshes.size(); ++m) {
    Put(meshSection, uint32_t(int64_t(at[1] + 12 + 20 * m) - int64_t(at[4])));
    Put(meshSection, uint32_t(arrays + 16 * m));
    Put(meshSection, 0u);
    Put(meshSection, uint32_t(int64_t(at[6] + 12 + 4 * size_t(meshes[m].material)) - int64_t(at[4])));
    Put(meshSection, 0u);
    Append(groups, Table(1, 4));
    Put(groups, uint32_t(int64_t(at[0] + groupAt) - int64_t(at[4])));
    groupAt += uint32_t(28 + 2 * meshes[m].boneGroup.size());
  }
  Append(meshSection, groups);
  Append(out, meshSection);
  for (int i = 0; i < 11; ++i) Patch(out, table + 4 * size_t(i), uint32_t(at[i] - 24));
  return out;
}

std::string Material(const std::string& name, const std::string& shader, const std::string& inside) {
  return "<material name=\"" + name + "\" shader=\"" + shader + "\">" + inside + "</material>";
}
Bytes Mtl(const std::string& materials) {
  const std::string text = "<materialset>" + materials + "</materialset>";
  return {text.begin(), text.end()};
}
const char* const DIFFUSE = "<sampler name=\"DiffuseMap\" path=\"./skin.dds\"/>";

std::vector<pes::SklBone> Pose(const std::vector<TestBone>& bones) {
  std::vector<pes::SklBone> pose;
  for (const TestBone& b : bones) pose.push_back({b.name, -1, {1, 0, 0, b.at.x, 0, 1, 0, b.at.y, 0, 0, 1, b.at.z}});
  return pose;
}

const std::vector<TestBone> ARM = {
    {"sk_upperarm_l", {0.2f, 1.5f, 0}}, {"sk_forearm_l", {0.4f, 1.4f, 0}}, {"dsk_forearm_l", {0.5f, 1.35f, 0}}};

// A triangle: a vertex on the upper arm, one on the forearm, one on the forearm's helper.
TestMesh Triangle() {
  TestMesh mesh;
  mesh.boneGroup = {0, 1, 2};
  mesh.vertices = {{.pos = {0.2f, 1.4f, 0}, .uv = {0, 0}, .joints = {0}},
                   {.pos = {0.5f, 1.4f, 0}, .uv = {1, 0}, .joints = {1}},
                   {.pos = {0.5f, 1.2f, 0}, .uv = {1, 1}, .joints = {2}}};
  mesh.faces = {0, 1, 2};
  return mesh;
}

std::optional<pes::Fmdl> Parse(const Bytes& model, const Bytes& mtl, const std::vector<pes::SklBone>& pose, std::string* error) {
  return pes::ParseOldModel(model, mtl, pose, error);
}

void ExpectNear(const pes::Vec3& a, const pes::Vec3& b) {
  EXPECT_NEAR(a.x, b.x, 1e-5f);
  EXPECT_NEAR(a.y, b.y, 1e-5f);
  EXPECT_NEAR(a.z, b.z, 1e-5f);
}

TEST(OldModel, KeepsAModelMadeInPes21sPose) {
  const Bytes model = Model(ARM, {"skin"}, {Triangle()});
  const Bytes mtl = Mtl(Material("skin", "Basic_C", DIFFUSE));
  std::string error;
  const auto out = Parse(model, mtl, Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  ASSERT_EQ(out->meshes.size(), 1u);
  const pes::FmdlMesh& mesh = out->meshes[0];
  EXPECT_EQ(mesh.pos, (std::vector<pes::Vec3>{{0.2f, 1.4f, 0}, {0.5f, 1.4f, 0}, {0.5f, 1.2f, 0}}));
  EXPECT_EQ(mesh.indices, (std::vector<uint32_t>{0, 2, 1}));  // .fmdl faces turn the other way
  EXPECT_EQ(mesh.boneGroup, (std::vector<int>{0, 1, 2}));
  ASSERT_EQ(mesh.joints.size(), 3u);
  EXPECT_EQ(mesh.joints[2][0], 2);
  EXPECT_EQ(out->bones[2].name, "dsk_forearm_l");
  EXPECT_EQ(out->bones[2].parent, 1);
  ExpectNear(out->bones[2].worldPos, {0.5f, 1.35f, 0});
}

// PES21's tangent frame: w * cross(n, t) runs against +v; a mirrored picture turns it.
TEST(OldModel, TurnsTheTangentFrameWithTheTexture) {
  TestMesh plain = Triangle(), mirrored = Triangle();
  mirrored.vertices[2].uv = {1, -1};
  std::string error;
  const auto out = Parse(Model(ARM, {"skin"}, {plain, mirrored}), Mtl(Material("skin", "Basic_C", DIFFUSE)), Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  ASSERT_EQ(out->meshes[0].tan.size(), 3u);
  for (const pes::Vec4& t : out->meshes[0].tan) EXPECT_EQ(t.w, 1);
  for (const pes::Vec4& t : out->meshes[1].tan) EXPECT_EQ(t.w, -1);
  EXPECT_EQ(out->meshes[0].tan[0].x, 1);
}

// PES21's forearm rests turned about the elbow: what hangs on it and on its helper goes with it.
TEST(OldModel, MovesAModelOfAnotherRestPose) {
  std::vector<pes::SklBone> pose = Pose(ARM);
  pose[1].matrix = {0, -1, 0, 0.4f, 1, 0, 0, 1.4f, 0, 0, 1, 0};  // a quarter turn about z
  TestMesh mesh = Triangle();
  mesh.vertices.push_back({.pos = {0.5f, 1.4f, 0}, .joints = {0, 1}, .weights = {0.35f, 0.35f, 0, 0}});
  std::string error;
  const auto out = Parse(Model(ARM, {"skin"}, {mesh}), Mtl(Material("skin", "Basic_C", DIFFUSE)), pose, &error);
  ASSERT_TRUE(out) << error;
  const pes::FmdlMesh& m = out->meshes[0];
  ExpectNear(m.pos[0], {0.2f, 1.4f, 0});  // the upper arm did not move
  ExpectNear(m.pos[1], {0.4f, 1.5f, 0});
  ExpectNear(m.pos[2], {0.6f, 1.5f, 0});  // the helper's vertex turns about the elbow, not about the helper
  ExpectNear(m.pos[3], {0.45f, 1.45f, 0});  // half each, whatever the weights add up to
  EXPECT_EQ(m.weights[3].x, 0.35f);
  ExpectNear({m.tan[1].x, m.tan[1].y, m.tan[1].z}, {0, 1, 0});
  ExpectNear(out->bones[2].worldPos, {0.45f, 1.5f, 0});
}

TEST(OldModel, NamesBonesAsPes21DoesAndKeepsStillOnesStill) {
  const std::vector<TestBone> bones = {
      {"sk_upperarm_l", {0.2f, 1.5f, 0}}, {"dsk_upperarm_b_l", {0.3f, 1.4f, 0}}, {"dsk_static", {0, 0, 0}}, {"tail_01", {0, 1, -0.2f}}};
  TestMesh mesh = Triangle();
  mesh.boneGroup = {0, 1, 2};
  std::string error;
  const auto out = Parse(Model(bones, {"skin"}, {mesh}), Mtl(Material("skin", "Basic_C", DIFFUSE)), Pose({bones[0]}), &error);
  ASSERT_TRUE(out) << error;
  EXPECT_EQ(out->bones[1].name, "dsk_upperarm_l");
  EXPECT_EQ(out->bones[2].name, "static");
  EXPECT_EQ(out->bones[3].name, "tail_01");  // a bone of the model's own keeps its name and place
  ExpectNear(out->bones[3].worldPos, {0, 1, -0.2f});
}

TEST(OldModel, TakesTheShaderStatesAndPicturesOfTheMtl) {
  const Bytes mtl = Mtl(
      Material("uni_shirts", "Shirt_NB", "<sampler name=\"NormalMap\" path=\"model/character/uniform/common/n.dds\"/>") +
      Material("hairTubeShader", "Hair",
               "<sampler name=\"DiffuseMap\" path=\"./hair.dds\"/><sampler name=\"SpecularMap\" path=\"./spe.dds\"/>"
               "<state name=\"twosided\" value=\"1\"/><state name=\"alphatest\" value=\"1\"/><state name=\"alpharef\" value=\"254\"/>"
               "<state name=\"alphablend\" value=\"1\"/><vector name=\"HairColor\" x=\"0.5\" y=\"0\" z=\"0\" w=\"1\"/>") +
      Material("boots", "Boots", "<sampler name=\"SpecularMap\" path=\"%SYS_ZERO\"/>") +
      Material("shade", "Overlay", "<state name=\"alphablend\" value=\"1\"/>"));
  std::vector<TestMesh> meshes(4, Triangle());
  for (int i = 0; i < 4; ++i) meshes[size_t(i)].material = i;
  std::string error;
  const auto out = Parse(Model(ARM, {"uni_shirts", "hairTubeShader", "boots", "shade"}, meshes), mtl, Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  ASSERT_EQ(out->materials.size(), 4u);
  const auto texture = [&](const pes::FmdlMaterial& m, const std::string& role) {
    for (const auto& [r, i] : m.textures)
      if (r == role) return out->textures[size_t(i)].directory + "|" + out->textures[size_t(i)].filename;
    return std::string("none");
  };
  EXPECT_EQ(out->materials[0].technique, "pes3DDF_Uniform");
  EXPECT_EQ(texture(out->materials[0], "NormalMap_Tex_NRM"), "model/character/uniform/common/|n.dds");

  const pes::FmdlMaterial& hair = out->materials[1];
  EXPECT_EQ(hair.technique, "pes3DDF_Hair2");
  EXPECT_EQ(hair.shader, "Hair");
  EXPECT_EQ(texture(hair, "Base_Tex_SRGB"), "./|hair.dds");
  EXPECT_EQ(texture(hair, "SpecularMap_Tex_LIN"), "./|spe.dds");
  const pes::FmdlMesh& hairMesh = out->meshes[1];
  EXPECT_EQ(hairMesh.alphaFlags, pes::FmdlMesh::TWO_SIDED | pes::FmdlMesh::BLENDED | pes::FmdlMesh::ALPHA_TESTED);
  EXPECT_TRUE(hairMesh.TestsFixedAlpha());
  std::map<std::string, float> params;
  for (const auto& [name, v] : hair.params) params[name] = v.x;
  EXPECT_FLOAT_EQ(params.at("AlphaRef"), 254.0f / 255.0f);
  EXPECT_EQ(params.at("HairColor"), 0.5f);

  EXPECT_EQ(out->materials[2].technique, "pes3DDF_Boots");
  EXPECT_EQ(texture(out->materials[2], "SpecularMap"), "|%SYS_ZERO");  // the boots' map is not PES21's
  EXPECT_EQ(out->materials[3].technique, "fox3DDC_Blin");           // laid over what is under it
  EXPECT_EQ(out->meshes[0].alphaFlags, 0);
}

// Headphones, hats and horns have no bones: a face.xml's "head" models are written in the head bone's frame.
TEST(OldModel, HangsABonelessModelOnTheHead) {
  TestMesh loose = Triangle();
  loose.boneGroup.clear();
  loose.vertices[0] = {.pos = {0.1f, 0, 0.1f}, .nrm = {1, 0, 0}};
  std::vector<pes::SklBone> pose = Pose(ARM);
  pose.push_back({"sk_head", -1, {0, 0, -1, 0, 1, 0, 0, 1.64f, 0, -1, 0, 0.054f}});  // x up, y back, z to his right
  std::string error;
  auto out = Parse(Model({}, {"skin"}, {loose}), Mtl(Material("skin", "Basic_C", DIFFUSE)), pose, &error);
  ASSERT_TRUE(out) << error;
  pes::HangOnHead(*out, pose);
  const pes::FmdlMesh& mesh = out->meshes[0];
  ExpectNear(mesh.pos[0], {-0.1f, 1.74f, 0.054f});
  ExpectNear(mesh.nrm[0], {0, 1, 0});
  ASSERT_EQ(mesh.boneGroup.size(), 1u);
  EXPECT_EQ(out->bones[size_t(mesh.boneGroup[0])].name, "sk_head");
  ASSERT_EQ(mesh.joints.size(), mesh.pos.size());
  EXPECT_EQ(mesh.weights[2].x, 1);

  auto skinned = Parse(Model(ARM, {"skin"}, {Triangle()}), Mtl(Material("skin", "Basic_C", DIFFUSE)), pose, &error);
  ASSERT_TRUE(skinned) << error;
  pes::HangOnHead(*skinned, pose);
  ExpectNear(skinned->meshes[0].pos[0], {0.2f, 1.4f, 0});
  EXPECT_EQ(skinned->meshes[0].boneGroup.size(), 3u);
}

TEST(OldModel, ReadsTheWesysPackedFiles) {
  const auto pack = [](const Bytes& plain) {
    Bytes packed(compressBound(uLong(plain.size())));
    uLongf size = uLongf(packed.size());
    compress(packed.data(), &size, plain.data(), uLong(plain.size()));
    Bytes out = {0, 0x10, 1, 'W', 'E', 'S', 'Y', 'S'};
    Put(out, uint32_t(size)), Put(out, uint32_t(plain.size()));
    out.insert(out.end(), packed.begin(), packed.begin() + long(size));
    return out;
  };
  std::string error;
  const auto out = Parse(pack(Model(ARM, {"skin"}, {Triangle()})), pack(Mtl(Material("skin", "Basic_C", DIFFUSE))), Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  EXPECT_EQ(out->meshes[0].pos.size(), 3u);
}

// The 4cc packs hide a part by naming an .mtl that does not hold its material: the rest of the model is drawn.
TEST(OldModel, LeavesOutWhatHasNoMaterialOrNoFaces) {
  std::vector<TestMesh> meshes(3, Triangle());
  meshes[1].material = 1;
  meshes[2].vertices.clear();
  meshes[2].faces.clear();
  const Bytes model = Model(ARM, {"skin", "hidden"}, meshes);
  std::string error;
  const auto out = Parse(model, Mtl(Material("skin", "Basic_C", DIFFUSE)), Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  ASSERT_EQ(out->meshes.size(), 1u);
  EXPECT_EQ(out->materials[size_t(out->meshes[0].materialIndex)].name, "skin");
  const auto hidden = Parse(model, Mtl(""), Pose(ARM), &error);
  ASSERT_TRUE(hidden) << error;
  EXPECT_TRUE(hidden->meshes.empty());
  // Two .mtl one after the other: the second fills what the first lacks, the first wins a name both have.
  Bytes both = Mtl(Material("skin", "Basic_C", DIFFUSE));
  Append(both, Mtl(Material("skin", "Constant", DIFFUSE) + Material("hidden", "Basic_C", DIFFUSE)));
  const auto filled = Parse(model, both, Pose(ARM), &error);
  ASSERT_TRUE(filled) << error;
  ASSERT_EQ(filled->meshes.size(), 2u);
  EXPECT_EQ(filled->materials[size_t(filled->meshes[0].materialIndex)].shader, "Basic_C");
}

// A geometry without vertices may name its data past the end of the file, as the stock ones do.
TEST(OldModel, ReadsAMeshWithoutVerticesNamingDataPastTheEnd) {
  TestMesh nothing = Triangle();
  nothing.vertices.clear();
  nothing.faces.clear();
  Bytes model = Model(ARM, {"skin"}, {nothing});
  uint32_t geometry = 0;
  std::memcpy(&geometry, model.data() + 36 + 4, 4);
  // The geometry's first field: after the record, the vertex set and the field table's header.
  Patch(model, 24 + geometry + 12 + 20 + 16 + 20, uint32_t(model.size() * 2));
  std::string error;
  const auto out = Parse(model, Mtl(Material("skin", "Basic_C", DIFFUSE)), Pose(ARM), &error);
  ASSERT_TRUE(out) << error;
  EXPECT_TRUE(out->meshes.empty());
}

TEST(OldModel, SaysWhatIsWrongWithABrokenInput) {
  const Bytes model = Model(ARM, {"skin"}, {Triangle()});
  const Bytes mtl = Mtl(Material("skin", "Basic_C", DIFFUSE));
  std::string error;
  EXPECT_FALSE(Parse(model, Mtl("<material name=\"skin\" shader=\"Basic_C"), {}, &error));
  EXPECT_FALSE(error.empty());
  const Bytes cut(mtl.begin(), mtl.end() - 15);  // the set does not end
  error.clear();
  EXPECT_FALSE(Parse(model, cut, {}, &error));
  EXPECT_FALSE(error.empty());
  TestMesh beyond = Triangle();
  beyond.faces = {0, 1, 3};
  error.clear();
  EXPECT_FALSE(Parse(Model(ARM, {"skin"}, {beyond}), mtl, {}, &error));
  EXPECT_FALSE(error.empty());
}

// Cut short anywhere, or with any word of it wrong, a file parses or says why not: it never reads past its end
// (run under AddressSanitizer this is what proves it).
TEST(OldModel, SurvivesAnyDamage) {
  const Bytes model = Model(ARM, {"skin"}, {Triangle()});
  const Bytes mtl = Mtl(Material("skin", "Basic_C", DIFFUSE));
  std::string error;
  for (size_t n = 0; n < model.size(); ++n) {
    const Bytes cut(model.begin(), model.begin() + long(n));
    error.clear();
    if (!Parse(cut, mtl, Pose(ARM), &error)) EXPECT_FALSE(error.empty()) << n;
  }
  for (size_t at = 0; at + 4 <= model.size(); ++at)
    for (const uint32_t bad : {0xFFFFFFFFu, 0x7FFFFFFFu, 0x10000u}) {
      Bytes damaged = model;
      Patch(damaged, at, bad);
      error.clear();
      if (!Parse(damaged, mtl, Pose(ARM), &error)) EXPECT_FALSE(error.empty()) << at;
    }
  for (size_t n = 0; n < mtl.size(); ++n) Parse(model, Bytes(mtl.begin(), mtl.begin() + long(n)), {}, &error);
}

}  // namespace
