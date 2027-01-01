// Between PES's match and the rules of this module.
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "along_path.hpp"
#include "append_record.hpp"
#include "callees.hpp"
#include "clear_big.hpp"
#include "copy_record.hpp"
#include "cut_the_ball.hpp"
#include "drop_entries.hpp"
#include "in_marked_span.hpp"
#include "line_drop.hpp"
#include "man_in_range.hpp"
#include "man_step.hpp"
#include "marked_opposite.hpp"
#include "mate_near_ball.hpp"
#include "meet_in_area.hpp"
#include "merge_sorted.hpp"
#include "near_free_holder.hpp"
#include "nearest_tick.hpp"
#include "men_in_the_way.hpp"
#include "only_him_near.hpp"
#include "pitch_parts.hpp"
#include "rank_lists.hpp"
#include "reaction_ticks.hpp"
#include "run_ahead_of_ball.hpp"
#include "run_point.hpp"
#include "small_ones.hpp"
#include "start_action.hpp"
#include "stretched_man.hpp"
#include "unit_vector.hpp"
#include "up_with_the_ball.hpp"
#include "wide_near_ball.hpp"
#include "wide_place.hpp"
#include "wide_target.hpp"

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifth = 0x28, kSixth = 0x30, kSeventh = 0x38, kEighth = 0x40;

// (men, teams, left out, side, way, keeper too, ticks ahead, turn a point back first)
void InTheWay(PesState& s) {
  constexpr uint64_t kBelow = 0x198;  // eight registers and 344 bytes
  constexpr uint64_t kMain = 0x1436F3DC8, kOnPitch = 0x1748, kPosition = 0x55C, kVelocity = 0x574;
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX], teams = s.gpr[RDX];
  const uint32_t left_out = uint32_t(s.gpr[R8]), side = uint32_t(s.gpr[R9]);
  const uint64_t way_at = s.rd(entry + kFifth, 8);
  const bool keeper_too = s.rd(entry + kSixth, 1) != 0;
  const uint32_t ticks = uint32_t(s.rd(entry + kSeventh, 4));
  const bool unused = s.rd(entry + kEighth, 1) != 0;

  struct World {
    PesState& s;
    uint64_t entry, teams, way_at, team;
    uint32_t side;
    uint64_t motion = 0;
    // places on PES's stack
    uint64_t there() const { return entry - 0x158; }
    uint64_t back() const { return entry - 0x130; }
    uint64_t middle_end() const { return entry - 0x120; }
    uint64_t there_again() const { return entry - 0xF8; }
    uint64_t crossing() const { return entry - 0x110; }

    uint32_t keeper() { return CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams, side); }
    bool playing(uint32_t man) { return s.rd(team + man + kOnPitch, 1) != 0; }
    const float* position(uint32_t man) {
      motion = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), man);
      return &At<float>(motion + kPosition);
    }
    const float* velocity(uint32_t) { return &At<float>(motion + kVelocity); }
    uint32_t side_of(uint32_t man) {
      return CallFromPesFrame<uint32_t>(s, pes_fn_14043C410, man);
    }
    void put(uint64_t at, const float* place) {
      for (int k = 0; k < 3; ++k) s.wr(at + 4 * k, std::bit_cast<uint32_t>(place[k]), 4);
    }
    void keep(const float* place) { put(there(), place); }
    float bearing_from_start(const float*) {
      const uint64_t answer = CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, way_at, entry + kEighth, there());
      return At<float>(answer);
    }
    bool in_the_area(const float* place) {
      const pes::lanes::Way& way = At<pes::lanes::Way>(way_at);
      put(there_again(), place);
      put(back(), way.start);
      const uint64_t turned = CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, way_at + 0xC, entry + 0x8, 180.0f);
      CallFromPesFrame(s, pes_fn_140A8F7C0, back(), turned, way.reach);
      return CallFromPesFrame<bool>(s, pes_fn_140A53DF0, teams, there_again(), back(), way.direction, way.opening, way.reach + way.length,
                                    way.reach);
    }
    bool run_crosses_middle(const float* from, const float*) {
      const pes::lanes::Way& way = At<pes::lanes::Way>(way_at);
      put(middle_end(), way.start);
      const float zero[3] = {};
      put(crossing(), zero);
      CallFromPesFrame(s, pes_fn_140A8F7C0, middle_end(), way_at + 0xC, way.length);
      return CallFromPesFrame<bool>(s, pes_fn_140A90D80, crossing(), way_at, middle_end(), reinterpret_cast<uint64_t>(from), there());
    }
  };

  s.gpr[RSP] = entry - kBelow;
  if (unused) {  // a place behind the start is worked out and then written over: nothing reads it
    const pes::lanes::Way& way = At<pes::lanes::Way>(way_at);
    const float place[3] = {way.start[0], 0.0f, way.start[2]};
    for (int k = 0; k < 3; ++k) s.wr(entry - 0x158 + 4 * k, std::bit_cast<uint32_t>(place[k]), 4);
    const uint64_t turned = CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, way_at + 0xC, entry + kEighth, 180.0f);
    CallFromPesFrame(s, pes_fn_140A8F7C0, entry - 0x158, turned, way.reach);
  }
  World world{s, entry, teams, way_at, s.rd(s.rd(kMain, 8) + 0x270, 8), side};
  pes::lanes::MenInTheWay(world, At<pes::lanes::Men>(out), At<pes::lanes::Way>(way_at), side, left_out, keeper_too, ticks);
  s.gpr[RSP] = entry;
}

// (ball, place, our man's place, opponent's place, the ball's speed, mind our man) -> metres off the way, or -1
void CutTheBall(PesState& s) {
  constexpr uint64_t kBelow = 0xD8;  // three registers and 192 bytes
  const uint64_t entry = s.gpr[RSP], ball = s.gpr[RCX], place = s.gpr[RDX], man = s.gpr[R8], opponent = s.gpr[R9];
  const uint64_t speed = s.rd(entry + kFifth, 8);
  const bool mind_our_man = s.rd(entry + kSixth, 1) != 0;

  struct World {
    PesState& s;
    uint64_t entry, ball, place, man, speed;
    float bearing_to_man() {
      CallFromPesFrame(s, pes_fn_140439E50, entry + 0x10, ball, man);
      CallFromPesFrame(s, pes_fn_140439E50, entry + 0x8, ball, place);  // both are asked before either is read
      return At<float>(entry + 0x10);
    }
    float bearing_to_place() { return At<float>(entry + 0x8); }
    float ticks_per_second() { return CallFromPesFrame<float>(s, pes_fn_141E532D0); }
    float ball_speed() { return At<float>(speed); }
  };

  s.gpr[RSP] = entry - kBelow;
  World world{s, entry, ball, place, man, speed};
  const float off = pes::lanes::OffTheWay(world, &At<float>(ball), &At<float>(place), &At<float>(man), &At<float>(opponent), mind_our_man);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, off);
}

}  // namespace

PES_REPLACE_ANSWERS(14069CD40, CutTheBall, pes::kAnswersAFloat)
PES_REPLACE(14063CD90, InTheWay, {s.gpr[RCX], sizeof(pes::lanes::Men)})
