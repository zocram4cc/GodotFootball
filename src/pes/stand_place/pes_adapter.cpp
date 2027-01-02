// Where a man stands (0x1409F5530), read from and written to PES's memory. See README.md.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(1423E7FD0) X(140A43180) X(14234E8E0) X(140A627E0) X(140A43190) X(140A44070) X(140A61B70) X(1409F5840) X(140A60F00) X(140A610B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::stand_place::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrameBytes = 0x88, kMatchOfMain = 0x270, kSceneOfMain = 0x3B0, kMatchKind = 0x1168, kMatchState = 0x116C, kMatchPhase = 0x1554;
constexpr uint64_t kTeamPlaces = 0x4B4C, kPlaceBytes = 12, kTeamForward = 0x254, kLineObject = 0x18, kLineOfObject = 0x58;

class Place {
 public:
  Place(PesState& s, uint64_t out, uint64_t man, uint64_t extra, uint64_t match_ai)
      : s_(s), out_(out), man_(man), extra_(extra), match_ai_(match_ai) {}

  void Find() {
    const uint64_t match = At<uint64_t>(Main() + kMatchOfMain);
    const int32_t signed_player = At<int32_t>(man_);
    const uint32_t side = signed_player > 10 && signed_player < kPlayers;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    const uint32_t player = At<uint32_t>(man_);
    const uint32_t slot = player < uint32_t(kPlayers) ? player % kTeamSize : 0;
    At<Vec3>(out_) = At<Vec3>(team + kTeamPlaces + kPlaceBytes * slot);
    x_ = At<float>(out_);
    z_ = At<float>(out_ + 8);
    float own_x = x_, own_z = z_;
    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    scene_ = At<uint64_t>(Main() + kSceneOfMain);
    const bool in_scene = scene_ != 0 && Ask<bool>(pes_fn_1423E7FD0, scene_) && Ask<bool>(pes_fn_140A43180, scene_, At<uint32_t>(man_));

    const int32_t state = At<int32_t>(match + kMatchState);
    if (state == 1) {
      if (in_scene) ByTheSceneCode();
    } else if (uint32_t(state - 2) <= 1) {
      Ask(pes_fn_1409F5840, man_, match_ai_, AddressOf(own_x), AddressOf(own_z), forward, extra_);
      if (!in_scene || KeepsHisOwn()) x_ = own_x, z_ = own_z;
      else FromTheScene();
    }

    At<float>(out_) = x_;
    At<float>(out_ + 8) = z_;
    const uint32_t kind = At<uint32_t>(match + kMatchKind);
    if (kind <= 10 && (kNumbers.dead_ball_kinds >> kind & 1) && At<int32_t>(match + kMatchPhase) == kNumbers.kind_cleared) {
      At<float>(out_) = 0.0f;
      At<float>(out_ + 8) = kNumbers.cleared_z_m;
    }
  }

 private:
  void ByTheSceneCode() {
    const uint32_t code = Ask<uint32_t>(pes_fn_14234E8E0, scene_);
    if (code <= 24 && (kNumbers.scene_codes_ball >> code & 1) &&
        Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0) != At<uint32_t>(man_))
      FromTheScene();
    if (code == kNumbers.code_line) {
      if (At<uint32_t>(man_) - uint32_t(kTeamSize) > 10)
        x_ = At<float>(At<uint64_t>(match_ai_ + kLineObject) + kLineOfObject) - kNumbers.short_of_line_m;
    } else if (code == kNumbers.code_named) {
      const uint64_t named = Ask<uint64_t>(pes_fn_140A61B70, Object());
      if (At<uint32_t>(named + 4) != At<uint32_t>(man_)) {
        FromTheScene();
      } else {
        x_ = At<float>(named + 0x28);
        z_ = At<float>(named + 0x2C);
      }
    }
  }

  // In states 2 and 3: does the scene leave him the place 0x1409F5840 found. PES asks the scene's kind anew before every test.
  bool KeepsHisOwn() {
    const auto kind = [&] { return Ask<int32_t>(pes_fn_140A60F00, Object()); };
    const auto is_him = [&] { return Ask<uint32_t>(pes_fn_140A610B0, Object()) == At<uint32_t>(man_); };
    if (kind() == 5 || kind() == 3 || kind() == 2) {
      if (is_him()) return true;
    }
    return kind() == 4;
  }

  uint64_t Object() { return Ask<uint64_t>(pes_fn_140A44070, scene_); }
  void FromTheScene() {
    Ask(pes_fn_140A43190, scene_, out_, At<uint32_t>(man_));
    x_ = At<float>(out_);
    z_ = At<float>(out_ + 8);
  }
  template <typename R = void, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }

  PesState& s_;
  const uint64_t out_, man_, extra_, match_ai_;
  uint64_t scene_ = 0;
  float x_ = 0.0f, z_ = 0.0f;
};

// (the place, the man's handle, handed on to 0x1409F5840, the match's AI) -> the place
void StandingPlace(PesState& s) {
  const uint64_t out = s.gpr[RCX], man = s.gpr[RDX], extra = s.gpr[R8], match_ai = s.gpr[R9];
  s.gpr[RSP] -= kFrameBytes;
  Place(s, out, man, extra, match_ai).Find();
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F5530, StandingPlace, 8, {s.gpr[RCX], sizeof(Vec3)})
