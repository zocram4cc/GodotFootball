// A movie as it is shown: which clips stand where, frame by frame.
#include <algorithm>
#include <cmath>
#include <tuple>

#include "pes/afp.hpp"

namespace pes::afp {

Player::Player(const Movie& movie) : movie_(movie), root_(Make(movie.root)) {}

std::unique_ptr<Player::Node> Player::Make(const Clip& clip) const {
  auto node = std::make_unique<Node>();
  node->clip = &clip;
  Go(*node, 0);
  return node;
}

// The display list of a frame is what the frames up to it have placed. A child that is already there stays the same one.
void Player::Go(Node& node, int frame) const {
  const bool on = frame == node.frame + 1 && !node.children.empty();
  std::map<int, Child> before;
  if (!on) before.swap(node.children);
  for (int f = on ? frame : 0; f <= frame; ++f)
    for (const Placement& p : node.clip->frames[size_t(f)]) {
      if (p.remove) {
        node.children.erase(p.depth);
        continue;
      }
      const auto at = node.children.find(p.depth);
      if (p.source < 0 || p.update) {
        if (at == node.children.end()) continue;
        Placement& now = at->second.placed;
        if (p.matrix) now.matrix = p.matrix;
        if (p.multiply) now.multiply = p.multiply, now.add = p.add;
        if (p.source < 0 || p.source == now.source) continue;
      }
      Child child{p, nullptr};
      const auto was = before.find(p.depth);
      if (was != before.end() && was->second.node && was->second.placed.source == p.source && was->second.placed.object == p.object)
        child.node = std::move(was->second.node);
      else if (const auto clip = movie_.clips.find(p.source); clip != movie_.clips.end())
        child.node = Make(clip->second);
      node.children[p.depth] = std::move(child);
    }
  node.frame = frame;
  node.playing = !node.clip->StopsAt(frame);
}

bool Player::Advance(Node& node) const {
  bool moved = node.playing;
  if (node.playing) Go(node, (node.frame + 1) % int(node.clip->frames.size()));
  for (auto& [depth, child] : node.children)
    if (child.node && Advance(*child.node)) moved = moved || !child.node->clip->labels.empty();
  return moved;
}
void Player::Advance() { Advance(*root_); }

void Player::Finish() {
  constexpr int kLongest_frames = 600;
  for (int i = 0; i < kLongest_frames && Advance(*root_); ++i) {}
}

void Player::Hold(Node& node, const std::string& name, const std::string& clip, const std::string& in, float part) const {
  for (auto& [depth, child] : node.children) {
    if (!child.node) continue;
    if (name == in && child.placed.name == clip) {
      Go(*child.node, int(std::lround(std::clamp(part, 0.f, 1.f) * float(child.node->clip->frames.size() - 1))));
      child.node->playing = false;
    } else {
      Hold(*child.node, child.placed.name, clip, in, part);
    }
  }
}
void Player::Hold(const std::string& clip, const std::string& in, float part) { Hold(*root_, "", clip, in, part); }

void Player::Play(Node& node, const std::string& label, const std::string& in) const {
  if (const auto at = node.clip->labels.find(label); in.empty() && at != node.clip->labels.end() && at->second < int(node.clip->frames.size())) Go(node, at->second);
  const size_t cut = in.find('/');  // "outer/inner": the clip `inner` that lies in one called `outer`
  for (auto& [depth, child] : node.children)
    if (child.node) Play(*child.node, label, child.placed.name != in.substr(0, cut) ? in : cut == std::string::npos ? "" : in.substr(cut + 1));
}
void Player::Play(const std::string& label, const std::string& in) { Play(*root_, label, in); }

void Player::Stand(const std::string& label) {
  const auto at = root_->clip->labels.find(label);
  if (at == root_->clip->labels.end() || at->second >= int(root_->clip->frames.size())) return;
  Go(*root_, at->second);
  root_->playing = false;
}

std::optional<Box> Player::Around(const Child& mask, const Matrix& matrix) const {
  const Matrix m = mask.placed.matrix ? matrix * *mask.placed.matrix : matrix;
  if (mask.node) {
    std::optional<Box> all = Box{};
    bool first = true;
    for (const auto& [depth, child] : mask.node->children) {
      const std::optional<Box> one = Around(child, m);
      if (!one) return std::nullopt;
      all = first ? *one : Box{std::min(all->left, one->left), std::min(all->top, one->top), std::max(all->right, one->right), std::max(all->bottom, one->bottom)};
      first = false;
    }
    return all;
  }
  const auto shape = movie_.shapes.find(mask.placed.source);
  if (shape == movie_.shapes.end()) return std::nullopt;
  const float w = shape->second.width, h = shape->second.height;
  const auto [left, right] = std::minmax({m.tx, m.tx + m.a * w, m.tx + m.c * h, m.tx + m.a * w + m.c * h});
  const auto [top, bottom] = std::minmax({m.ty, m.ty + m.b * w, m.ty + m.d * h, m.ty + m.b * w + m.d * h});
  return Box{left, top, right, bottom};
}

void Player::Draw(const Node& node, const Matrix& matrix, const Colour& multiply, const Colour& add, const std::optional<Box>& window,
                  std::vector<const std::string*>& path, std::vector<Drawn>& out) const {
  std::vector<std::pair<int, Box>> masks;  // to which depth, and what they leave
  for (const auto& [depth, child] : node.children) {
    const Placement& p = child.placed;
    const Matrix m = p.matrix ? matrix * *p.matrix : matrix;
    std::optional<Box> seen = window;
    for (const auto& [to, box] : masks)
      if (depth <= to)
        seen = seen ? Box{std::max(seen->left, box.left), std::max(seen->top, box.top), std::min(seen->right, box.right), std::min(seen->bottom, box.bottom)} : box;
    if (p.cuts_to)
      if (const std::optional<Box> box = Around(child, matrix)) masks.emplace_back(p.cuts_to, *box);
    const Colour by = p.multiply.value_or(Colour{}), plus = p.add.value_or(kNoAdd);
    const Colour mul{multiply.r * by.r, multiply.g * by.g, multiply.b * by.b, multiply.a * by.a};
    const Colour sum{add.r + multiply.r * plus.r, add.g + multiply.g * plus.g, add.b + multiply.b * plus.b, add.a + multiply.a * plus.a};
    if (child.node) {
      if (!p.name.empty()) path.push_back(&p.name);
      Draw(*child.node, m, mul, sum, seen, path, out);
      if (!p.name.empty()) path.pop_back();
      continue;
    }
    Drawn d;
    d.path = path;
    d.matrix = m;
    d.multiply = mul;
    d.add = sum;
    d.window = seen;
    if (const auto image = movie_.images.find(p.source); image != movie_.images.end()) d.image = &image->second;
    else if (const auto shape = movie_.shapes.find(p.source); shape != movie_.shapes.end()) {
      d.width = shape->second.width, d.height = shape->second.height;
      if (!p.cuts_to) d.fill = shape->second.fill;
    }
    else continue;
    out.push_back(std::move(d));
  }
}
std::vector<Player::Drawn> Player::Draw() const {
  std::vector<Drawn> out;
  std::vector<const std::string*> path;
  Draw(*root_, {}, {}, kNoAdd, std::nullopt, path, out);
  return out;
}

}  // namespace pes::afp
