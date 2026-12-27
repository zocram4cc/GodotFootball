#include "gdext/pes_skin.hpp"

#include <string>

namespace godot {
namespace {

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

std::vector<Vector3> RestPlaces(const std::vector<pes::AskBone>& names) {
  std::vector<Vector3> rest;
  for (const pes::AskBone& b : names) rest.push_back(ToGodot(b.local) + (b.parent >= 0 ? rest[size_t(b.parent)] : Vector3()));
  return rest;
}

}  // namespace

Ref<Skin> SkinOntoPose(const std::vector<pes::AskBone>& names, const std::vector<pes::SklBone>& skl) {
  const std::vector<Vector3> rest = RestPlaces(names);
  Ref<Skin> skin;
  skin.instantiate();
  for (size_t i = 0; i < names.size(); ++i) {
    Transform3D bind(Basis(), rest[i]);  // of a bone the model does not have
    for (const pes::SklBone& b : skl)
      if (const auto& m = b.matrix; b.name == names[i].name) bind = Transform3D(Basis(m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10]), ToGodot(b.Position()));
    skin->add_bind(int(i), bind.affine_inverse());
  }
  return skin;
}

Ref<Skin> SkinOntoClips(const std::vector<pes::AskBone>& names, const std::vector<pes::SklBone>& skl) {
  const std::vector<Vector3> rest = RestPlaces(names);
  const std::vector<Quaternion> align = Alignment(names, rest, skl);
  Ref<Skin> skin;
  skin.instantiate();
  for (size_t i = 0; i < names.size(); ++i) {
    Vector3 render = rest[i];  // a bone the models do not have (the crane's root) rests where the clips have it
    for (const auto& b : skl)
      if (b.name == names[i].name) render = ToGodot(b.Position());
    // v_rest = rest_b + W_b (v_render - render_b)
    skin->add_bind(int(i), Transform3D(Basis(align[i].inverse()), render).affine_inverse());
  }
  return skin;
}

}  // namespace godot
