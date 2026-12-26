#include "gdext/pes_staff.hpp"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/skin.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

#include "gdext/pes_model.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/banner.hpp"
#include "pes/fpk.hpp"
#include "pes/match_frame.hpp"
#include "pes/skl.hpp"

namespace godot {
namespace {

// RE-APPROX(pes-re-pitch-people.md): the staff clips at the match ganis' rate; PES's own for them is not read.
constexpr double kClipFps = 30.0;
constexpr float kPosToMetres = 1.0f / 16384.0f;  // gani positions

Vector3 ToGodot(const pes::Vec3& v) { return Vector3(v.x, v.y, v.z); }

// The shortest arc that carries `from` onto `to`.
Quaternion Arc(const Vector3& from, const Vector3& to) { return Quaternion(from.normalized(), to.normalized()); }

// The turn that carries `primary` onto `onto` and then, about it, `secondary` as near `hinge` as it goes.
Quaternion FrameAlign(const Vector3& primary, const Vector3& onto, const Vector3& secondary, const Vector3& hinge) {
  const Quaternion swing = Arc(primary, onto);
  const Vector3 axis = onto.normalized();
  const auto flat = [&](const Vector3& v) { return (v - axis * v.dot(axis)).normalized(); };
  return Quaternion(axis, flat(swing.xform(secondary)).signed_angle_to(flat(hinge), axis)) * swing;
}

// Render pose -> the clips' rest pose, per bone of `anim`. The models hang their arms (.skl), the clips rest in a T-pose (.ask);
// the limbs are aligned as the players' are (rig/rig.cpp): the upper bone by the shortest arc, the lower ones also by the hinge,
// the z axis the binds of one limb share. The spine, neck and hips rest alike in both.
std::vector<Quaternion> Alignment(const std::vector<pes::AskBone>& names, const std::vector<Vector3>& anim,
                                  const std::vector<pes::SklBone>& skl) {
  std::vector<Quaternion> turn(names.size());
  const auto index = [&](const std::string& name) {
    for (size_t i = 0; i < names.size(); ++i)
      if (names[i].name == name) return int(i);
    return -1;
  };
  const auto bind = [&](const std::string& name) -> const pes::SklBone* {
    for (const auto& b : skl)
      if (b.name == name) return &b;
    return nullptr;
  };
  const auto column = [](const pes::SklBone& b, int c) { return Vector3(b.matrix[c], b.matrix[4 + c], b.matrix[8 + c]); };
  for (const std::string side : {"_l", "_r"}) {
    const std::string upper = "sk_upperarm" + side, fore = "sk_forearm" + side, hand = "sk_hand" + side;
    const std::string thigh = "sk_thigh" + side, leg = "sk_leg" + side;
    const pes::SklBone *u = bind(upper), *f = bind(fore), *h = bind(hand), *t = bind(thigh), *l = bind(leg);
    if (u && f && h && index(upper) >= 0 && index(fore) >= 0 && index(hand) >= 0) {
      const int iu = index(upper), iff = index(fore), ih = index(hand);
      const Vector3 upper_render = ToGodot(f->Position()) - ToGodot(u->Position());
      turn[iu] = Arc(upper_render, anim[iff] - anim[iu]);
      const Vector3 hinge = turn[iu].xform(column(*u, 2));
      turn[iff] = FrameAlign(column(*f, 0), Arc(ToGodot(h->Position()) - ToGodot(f->Position()), anim[ih] - anim[iff]).xform(column(*f, 0)),
                             column(*f, 2), hinge);
      turn[ih] = FrameAlign(column(*h, 0), turn[iff].xform(column(*h, 0)), column(*h, 2), hinge);
    }
    // These men have no feet: the shin keeps its bind to the thigh.
    if (t && l && index(thigh) >= 0 && index(leg) >= 0)
      turn[index(thigh)] = turn[index(leg)] = Arc(ToGodot(l->Position()) - ToGodot(t->Position()), anim[index(leg)] - anim[index(thigh)]);
  }
  return turn;
}

// The keys round `frame`: k and how far to the next.
std::pair<size_t, float> Key(const pes::GaniSegment& s, double frame) {
  size_t i = size_t(std::upper_bound(s.frames.begin(), s.frames.end(), uint32_t(frame)) - s.frames.begin()) - 1;
  if (i + 1 >= s.frames.size()) return {i, 0.0f};
  return {i, float((frame - s.frames[i]) / double(s.frames[i + 1] - s.frames[i]))};
}

Quaternion Turn(const pes::GaniSegment& s, double frame) {
  const auto [i, t] = Key(s, frame);
  const auto at = [&](size_t k) { return Quaternion(s.quats[k].x, s.quats[k].y, s.quats[k].z, s.quats[k].w).normalized(); };
  return t > 0 ? at(i).slerp(at(i + 1), t) : at(i);
}

Vector3 Place(const pes::GaniSegment& s, double frame) {
  const auto [i, t] = Key(s, frame);
  const auto at = [&](size_t k) { return Vector3(s.vecs[k].x, s.vecs[k].y, s.vecs[k].z) * kPosToMetres; };
  return t > 0 ? at(i).lerp(at(i + 1), t) : at(i);
}

// The bit of `hidden` that switches a man off; kShownFlags, which no scene sets, for none. Coaches and cranes have flags of
// their own, the others go by "demoGroup".
uint32_t FlagOf(const pes::StaffMan& m) {
  const uint32_t side = std::min(m.direction, 3u);
  if (m.kind == pes::kStaffCoach) return pes::kShownCoaches;
  if (m.kind == pes::kStaffCrane) return pes::kShownCrane + (side == 3 ? 1 : 0);  // left, right
  switch (m.group) {
    case pes::kStaffBench: return pes::kShownBench;
    case pes::kStaffRoute: return pes::kShownEntranceRoute;
    case pes::kStaffStand: return pes::kShownStands + side;
    case pes::kStaffCameramen: return pes::kShownCameramen + side;
    case pes::kStaffOthers: return pes::kShownOthers + side;
    default: return pes::kShownFlags;
  }
}

// The pictures the banners are composed of, as 8-bit RGBA.
pes::Picture Pixels(Ref<Image> image) {
  if (image.is_null()) return {};
  if (image->is_compressed()) image->decompress();
  image->convert(Image::FORMAT_RGBA8);
  const PackedByteArray data = image->get_data();
  const int width = image->get_width(), height = image->get_height();
  return {width, height, {data.ptr(), data.ptr() + size_t(width) * height * 4}};
}

Ref<ImageTexture> Uploaded(const pes::Picture& p) {
  PackedByteArray data;
  data.resize(int64_t(p.rgba.size()));
  std::memcpy(data.ptrw(), p.rgba.data(), p.rgba.size());
  Ref<Image> image = Image::create_from_data(p.width, p.height, false, Image::FORMAT_RGBA8, data);
  image->generate_mipmaps();
  return ImageTexture::create_from_image(image);
}

}  // namespace

void PesStaff::_bind_methods() {
  ClassDB::bind_method(D_METHOD("add_banners", "library", "stadium_id", "teams", "colours", "slogans"), &PesStaff::add_banners);
  ClassDB::bind_method(D_METHOD("build", "library", "stadium_id"), &PesStaff::build);
  ClassDB::bind_method(D_METHOD("update", "seconds", "ball", "hidden"), &PesStaff::update);
}

bool PesStaff::build(const Ref<PesLibrary>& library, int stadium_id) {
  if (library.is_null()) return false;
  for (const std::string& path : pes::StaffPacks(stadium_id)) Add(library, path, pes::kShownFlags);
  set_meta("placed", int64_t(men_.size()));
  update(0, Vector3(), 0);
  return !men_.empty();
}

void PesStaff::add_banners(const Ref<PesLibrary>& library, int stadium_id, const PackedInt32Array& teams,
                           const PackedColorArray& colours, const PackedInt32Array& slogans) {
  if (library.is_null() || teams.size() < 2 || colours.size() < 4 || slogans.size() < 2) return;
  const size_t first = men_.size();
  Add(library, pes::CheerPack(stadium_id), pes::kShownCheer);
  if (men_.size() == first) return;

  const auto& vfs = library->vfs();
  std::string err;
  const pes::BannerPictures load = [&](const std::string& name) {
    const Ref<Texture2D> t = LoadPesTexture(vfs, "Asset/model/bg/common/cheer/sourceimages/#windx11/" + name + ".ftex", &err);
    return t.is_valid() ? Pixels(t->get_image()) : pes::Picture();
  };
  std::array<pes::BannerTeam, 2> sides;
  for (int s = 0; s < 2; ++s) {
    for (int c = 0; c < 2; ++c) {
      const Color colour = colours[s * 2 + c];
      sides[s].colour[c][0] = uint8_t(colour.get_r8()), sides[s].colour[c][1] = uint8_t(colour.get_g8()),
      sides[s].colour[c][2] = uint8_t(colour.get_b8());
    }
    sides[s].slogans = int(slogans[s]);
    const String crest = String("common/render/symbol/flag/e_") + String::num_int64(teams[s]).lpad(6, "0") + "_r.png";
    if (const auto png = vfs.Read(std::string(crest.utf8().get_data()), &err)) {
      PackedByteArray data;
      data.resize(int64_t(png->size()));
      std::memcpy(data.ptrw(), png->data(), png->size());
      Ref<Image> image;
      image.instantiate();
      if (image->load_png_from_buffer(data) == OK) sides[s].crest = Pixels(image);
    }
  }
  const auto atlases = pes::ComposeBanners(sides, load);
  const Ref<ImageTexture> banner = Uploaded(atlases[0]), banner2 = Uploaded(atlases[1]);

  // The meshes' own pictures name the slots; PES hangs the composed atlases in their place.
  for (size_t i = first; i < men_.size(); ++i) {
    const TypedArray<Node> meshes = men_[i].node->find_children("*", "MeshInstance3D", true, false);
    for (int64_t m = 0; m < meshes.size(); ++m) {
      const Ref<Mesh> mesh = Object::cast_to<MeshInstance3D>(meshes[m])->get_mesh();
      for (int surface = 0; surface < mesh->get_surface_count(); ++surface) {
        ShaderMaterial* material = Object::cast_to<ShaderMaterial>(mesh->surface_get_material(surface).ptr());
        if (!material) continue;
        const String name = material->get_name();
        if (name == "banner_shader") material->set_shader_parameter("Base_Tex_SRGB", banner);
        else if (name == "banner_shader2") material->set_shader_parameter("Base_Tex_SRGB", banner2);
      }
    }
  }
  set_meta("banners", int64_t(men_.size() - first));
}

void PesStaff::Add(const Ref<PesLibrary>& library, const std::string& path, uint32_t flag) {
  const auto& vfs = library->vfs();
  std::string err;
  const auto fpkd = vfs.Read(path + "d", &err);
  const auto pack = vfs.Read(path, &err);
  if (!fpkd || !pack) return;
  const auto staff = pes::ReadStaff(*fpkd, &err);
  if (staff && staff->men.empty()) return;  // an empty override
  const auto fpk = pes::FpkArchive::Parse(*pack, &err);
  if (!fpk || !staff) {
    UtilityFunctions::push_warning("PES staff unreadable: ", String(path.c_str()), " (", String(err.c_str()), ")");
    return;
  }
  const auto member = [&](const std::string& name) -> std::span<const uint8_t> {
    for (const auto& e : fpk->entries)
      if (e.path == name) return std::span(*pack).subspan(e.offset, e.size);
    return {};
  };
  Ref<PesModelBuilder> builder;
  builder.instantiate();
  const auto model_of = [](Node3D* models, const std::string& name) -> Node3D* {
    for (int i = 0; models && i < models->get_child_count(); ++i)
      if (String(models->get_child(i)->get_meta("pes_member", "")) == String(name.c_str()))
        return Object::cast_to<Node3D>(models->get_child(i));
    return nullptr;
  };

  // One rig per .frig, one set of skinned models per rig, one parse per clip; what stands still is built unskinned, once.
  struct Rig {
    int bones = -1;  // rigs_
    Ref<Skin> skin;
    Node3D* models = nullptr;  // PesModelBuilder's, one child per fmdl
  };
  std::map<std::string, Rig> rig_of;
  std::map<std::string, int> clip_of;  // clips_, -1: unreadable
  std::vector<const Rig*> anime_rig;
  for (const pes::StaffAnime& anime : staff->animes) {
    const auto [rig, fresh] = rig_of.try_emplace(anime.rig);
    anime_rig.push_back(&rig->second);
    if (!fresh) continue;
    const auto names = pes::ParseAsk(member(anime.animSkeleton), &err);
    const auto skl = pes::ParseSkl(member(anime.skeleton), &err);
    const auto tracks = names ? pes::ParseStaffRig(member(anime.rig), *names, &err) : std::nullopt;
    if (!names || !skl || !tracks) {
      UtilityFunctions::push_warning("PES staff rig unreadable: ", String(anime.rig.c_str()), " (", String(err.c_str()), ")");
      continue;
    }
    std::vector<Vector3> rest;
    std::vector<Bone> bones;
    PackedStringArray list;
    for (size_t i = 0; i < names->size(); ++i) {
      const pes::AskBone& b = (*names)[i];
      rest.push_back(ToGodot(b.local) + (b.parent >= 0 ? rest[size_t(b.parent)] : Vector3()));
      bones.push_back({b.parent, rest.back(), (*tracks)[i]});
      list.push_back(String(b.name.c_str()));
    }
    const std::vector<Quaternion> align = Alignment(*names, rest, *skl);
    rig->second.skin.instantiate();
    for (size_t i = 0; i < names->size(); ++i) {
      Vector3 render = rest[i];  // a bone the models do not have (the crane's root) rests where the clips have it
      for (const auto& b : *skl)
        if (b.name == (*names)[i].name) render = ToGodot(b.Position());
      // v_rest = rest_b + W_b (v_render - render_b)
      rig->second.skin->add_bind(int(i), Transform3D(Basis(align[i].inverse()), render).affine_inverse());
    }
    rig->second.models = builder->build_model(library, String(path.c_str()), "", list);
    rig->second.bones = int(rigs_.size());
    rigs_.push_back(std::move(bones));
  }
  Node3D* still = nullptr;
  if (std::any_of(staff->men.begin(), staff->men.end(), [](const pes::StaffMan& m) { return m.anime < 0; }))
    still = builder->build_model(library, String(path.c_str()), "");

  std::map<std::tuple<int, int, int>, int> pose_of;  // rig, clip, start frame
  std::vector<int> anime_men(staff->animes.size(), 0);
  for (const pes::StaffMan& m : staff->men)
    if (m.anime >= 0) ++anime_men[size_t(m.anime)];
  for (const pes::StaffMan& m : staff->men) {
    const Rig* rig = m.anime >= 0 ? anime_rig[size_t(m.anime)] : nullptr;
    Node3D* model = model_of(rig ? rig->models : still, m.model);
    if (!model) continue;  // the pack does not ship it
    int pose = -1;
    if (rig) {
      const pes::StaffAnime& anime = staff->animes[size_t(m.anime)];
      if (rig->bones < 0 || anime.clips.empty()) continue;
      const std::string& name = anime.clips[size_t(m.place) % anime.clips.size()];
      const auto [clip, fresh] = clip_of.try_emplace(name, -1);
      if (fresh) {
        auto parsed = pes::ParseGani(member(name), &err);
        if (!parsed || !parsed->frameCount) {
          UtilityFunctions::push_warning("PES staff clip unreadable: ", String(name.c_str()), " (", String(err.c_str()), ")");
        } else {
          clip->second = int(clips_.size());
          clips_.push_back(std::move(*parsed));
        }
      }
      if (clip->second < 0) continue;
      // RE-APPROX(pes-re-pitch-people.md): PES's start of each man's clip is not read; a StadiumAnime's men are spread evenly over it.
      const uint32_t frames = clips_[size_t(clip->second)].frameCount;
      const int start = int(uint64_t(m.place) * frames / uint64_t(std::max(anime_men[size_t(m.anime)], 1)));
      const auto [known, first] = pose_of.try_emplace({rig->bones, clip->second, start}, int(poses_.size()));
      if (first) {
        Skeleton3D* skeleton = memnew(Skeleton3D);
        skeleton->set_name("Pose" + String::num_int64(int64_t(poses_.size())));
        for (size_t b = 0; b < rigs_[size_t(rig->bones)].size(); ++b) skeleton->add_bone("b" + String::num_int64(int64_t(b)));
        add_child(skeleton);
        poses_.push_back({skeleton, rig->bones, clip->second, double(start)});
      }
      pose = known->second;
    }

    Man man;
    const pes::Transform& t = m.transform;
    const Quaternion q(t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w);
    man.placed = Transform3D(Basis(q).scaled(ToGodot(t.scale)), ToGodot(t.translation));
    const Vector3 ahead = q.xform(Vector3(0, 0, 1));
    man.yaw = std::atan2(ahead.x, ahead.z);
    man.turn = Math::deg_to_rad(double(m.turn_deg));
    man.turn_speed = Math::deg_to_rad(double(m.turn_degps));
    man.flag = flag == pes::kShownFlags ? FlagOf(m) : flag;
    man.node = memnew(Node3D);
    man.node->set_transform(man.placed);
    man.node->add_child(model->duplicate());
    if (pose >= 0) {
      const NodePath skeleton = NodePath("../../../Pose" + String::num_int64(pose));
      const TypedArray<Node> meshes = man.node->find_children("*", "MeshInstance3D", true, false);
      for (int64_t i = 0; i < meshes.size(); ++i) {
        MeshInstance3D* mesh = Object::cast_to<MeshInstance3D>(meshes[i]);
        mesh->set_skin(rig->skin);
        mesh->set_skeleton_path(skeleton);
      }
    }
    add_child(man.node);
    men_.push_back(man);
  }
  for (const auto& [name, rig] : rig_of)
    if (rig.models) memdelete(rig.models);
  if (still) memdelete(still);
}

void PesStaff::update(double seconds, const Vector3& ball, int64_t hidden) {
  const double delta = std::max(seconds - seconds_, 0.0);
  seconds_ = seconds;
  for (const Pose& p : poses_) {
    const pes::Gani& clip = clips_[size_t(p.clip)];
    const double frame = std::fmod(p.start + seconds * kClipFps, double(clip.frameCount));
    const std::vector<Bone>& bones = rigs_[size_t(p.rig)];
    std::vector<Quaternion> turn(bones.size());
    std::vector<Vector3> at(bones.size());
    for (size_t i = 0; i < bones.size(); ++i) {
      const Bone& b = bones[i];
      const Quaternion parent = b.parent >= 0 ? turn[size_t(b.parent)] : Quaternion();
      at[i] = b.parent >= 0 ? at[size_t(b.parent)] + parent.xform(b.anim - bones[size_t(b.parent)].anim) : b.anim;
      turn[i] = parent;
      const pes::GaniUnit* unit = b.track.unit >= 0 && b.track.unit < int(clip.units.size()) ? &clip.units[size_t(b.track.unit)] : nullptr;
      if (unit && !unit->segments.empty() && !unit->segments[0].quats.empty()) {
        const Quaternion q = Turn(unit->segments[0], frame);
        turn[i] = b.track.turn == pes::StaffTurn::Local ? parent * q : q;
        if (b.track.turn == pes::StaffTurn::ModelPlaced && unit->segments.size() > 1 && !unit->segments[1].vecs.empty())
          at[i] = Place(unit->segments[1], frame);
      }
      p.skeleton->set_bone_pose_position(int(i), at[i]);
      p.skeleton->set_bone_pose_rotation(int(i), turn[i]);
    }
  }
  for (Man& m : men_) {
    m.node->set_visible(!(hidden >> m.flag & 1));
    if (m.turn <= 0) continue;
    // RE-APPROX(pes-re-pitch-people.md): what PES's "LimitedRotatableObjectLinks" turn after is taken to be the ball.
    const Vector3 to = ball - m.placed.origin;
    const double wanted = std::clamp(double(Math::wrapf(std::atan2(to.x, to.z) - m.yaw, -Math::PI, Math::PI)), -m.turn, m.turn);
    m.turned = Math::move_toward(m.turned, wanted, m.turn_speed * delta);
    m.node->set_transform(Transform3D(Basis(Vector3(0, 1, 0), m.turned) * m.placed.basis, m.placed.origin));
  }
}

}  // namespace godot
