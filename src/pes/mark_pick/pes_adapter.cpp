// Which opponent to take for place `n` of a marker's record (0x14062E240, asked by 0x140631CB0): the lowest score of distance, bonuses and
// penalties, or 255. It only answers. UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A48910) X(141E5D4C0) X(140A4DB20) X(141E532D0) X(14062FF60) X(140A63950) X(140630BA0) X(140A62180)        \
  X(140630D50) X(1404587B0) X(140439E50) X(140630780)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr uint32_t kPlayers = 22;
constexpr int kTeamSize = 11, kNobody = 255;

uint64_t Address(const void* it) { return reinterpret_cast<uint64_t>(it); }

class Pick {
 public:
  // `marker` is the marker's record (+0x10 his team), `asked` says for whom and where
  Pick(PesState& s, uint64_t orders, uint64_t marker, uint64_t asked, int32_t place) : s_(s), orders_(orders), marker_(marker), asked_(asked), n4_(place) {}

  int Run();

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return pes::CallFromPesFrame<R>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(kMain); }
  float Fps() { return Ask<float>(pes_fn_141E532D0); }
  uint64_t Body(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  static float Sq(float v) { return v * v; }

  PesState& s_;
  const uint64_t orders_, marker_, asked_;
  const int32_t n4_;
  const pes::mark_pick::Numbers n_;
};

int Pick::Run() {
  const uint64_t team_record = Ask<uint64_t>(pes_fn_140A48A30, Main(), At<uint32_t>(marker_ + 0x10));
  const uint64_t state = At<uint64_t>(Main() + 0x270);
  const uint64_t tuning = Ask<uint64_t>(pes_fn_141E5D4C0, At<uint64_t>(marker_ + 8), n_.tuning_record);
  const int32_t other_team = At<int32_t>(asked_ + 0x10);
  const uint8_t way_byte = At<uint8_t>(team_record + 0x254);
  const uint8_t line_men = At<uint8_t>(team_record + 0x877C);
  const int64_t asker = At<int32_t>(asked_);
  // what the asker has now: the team and the man of it
  const int32_t my_team = At<int32_t>(team_record + asker * 8 + 0x87D0);
  const uint8_t my_man = At<uint8_t>(team_record + asker * 8 + 0x87D4);
  const uint8_t their_men = At<uint8_t>(team_record + int64_t(my_team) * 20 + 0x8768);
  const float line = At<float>(team_record + int64_t(other_team) * 20 + 0x875C);
  float attack[4];
  Ask(pes_fn_140A4DB20, Address(attack), way_byte);
  const uint64_t spot = asked_ + int64_t(n4_) * 12;  // +0x1C the x, +0x24 the z of the place, in the team's frame
  const uint8_t loose = At<uint8_t>(asked_ + 0x36);
  const float way = float(int8_t(way_byte));
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(marker_) + 0x18);
  const float ball_x = At<float>(analysis + 0x2482C) * way, ball_z = At<float>(analysis + 0x24834) * way;
  const float reach = n_.reach_full / (Fps() * n_.reach_per_frame);
  const bool free_choice = Ask<bool>(pes_fn_14062FF60, marker_, asked_, n4_);

  // The nearest of the team to the place, and the one who has the man next to the asker's
  const int32_t team = At<int32_t>(marker_ + 0x10);
  int nearest = kNobody;
  uint32_t neighbour = kNobody;
  float nearest_squared = n_.nobody_squared;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(team * kTeamSize + k);
    if (man >= kPlayers || At<uint8_t>(state + int64_t(team) * kTeamSize + k + 0x1748) == 0) continue;
    const uint64_t seen = team_record + 0x4B4C + k * 12;
    const float squared = Sq(At<float>(seen + 8) * way - At<float>(spot + 0x24)) + Sq(At<float>(seen) * way - At<float>(spot + 0x1C));
    if (nearest_squared > squared) nearest = k, nearest_squared = squared;
    const int32_t his_team = At<int32_t>(team_record + 0x87D0 + k * 8);
    const uint8_t his_man = At<uint8_t>(team_record + 0x87D4 + k * 8);
    if (my_team != other_team) continue;
    bool next_to_me = false;
    if (his_team == other_team) {
      if (n4_ == 0) next_to_me = my_man != 0 && int(his_man) == int(my_man) - 1;
      else if (n4_ == 1) next_to_me = int(my_man) != int(their_men) - 1 && int(his_man) == int(my_man) + 1;
    } else if (!free_choice && other_team == 0 && his_team == 1) {
      if (my_man == 0 && his_man == 0) next_to_me = true;
      else next_to_me = int(my_man) == int(their_men) - 1 && int(his_man) == int(line_men) - 1;
    }
    if (next_to_me) neighbour = man;
  }

  int result = kNobody;
  float best = n_.best_start;
  for (int i = 0; i < kTeamSize; ++i) {
    if (At<int32_t>(team_record + 0x4C00 + i * 4) == 0 || int64_t(i) == asker) continue;
    if (At<int32_t>(asked_ + 0x14) == i || At<int32_t>(asked_ + 0x18) == i) continue;
    const int32_t side = At<int32_t>(marker_ + 0x10);
    float past_line = At<float>(tuning + 0x74);
    const uint32_t man = uint32_t(side * kTeamSize + i);
    if (man >= kPlayers || At<uint8_t>(state + man + 0x1748) == 0) continue;
    if (Ask<bool>(pes_fn_140A63950, At<uint64_t>(marker_), side, n_.told_to, man)) continue;
    if (Ask<bool>(pes_fn_140630BA0, marker_, asked_, orders_ + 20, man, n4_)) continue;
    const bool kept = At<int32_t>(orders_ + int64_t(n4_) * 4 + 0x28) == i;
    float bonus = 0.0f;
    if (kept) {
      bonus = n_.kept_bonus;
      past_line = At<float>(tuning + 0x70);
    } else if (At<uint8_t>(asked_ + 0x37) != 0) {
      continue;
    }
    const int32_t marks = At<int32_t>(team_record + 0x87D0 + i * 8);
    if (marks == my_team) {
      if (my_man == 0 && n4_ == 0) continue;
      if (int(my_man) == int(their_men) - 1 && n4_ == 1) continue;
    }
    const uint64_t seen = team_record + 0x4B4C + i * 12;
    const float seen_x = At<float>(seen) * way, seen_z = At<float>(seen + 8) * way;
    float score = std::sqrt(Sq(At<float>(spot + 0x24) - seen_z) + Sq(At<float>(spot + 0x1C) - seen_x));
    bool near = false;
    if (other_team == 1 && marks == 2) {
      if (Ask<int32_t>(pes_fn_140A62180, At<uint64_t>(marker_), At<int32_t>(marker_ + 0x10), other_team + 4) == 0 &&
          At<int32_t>(team_record + 0x6EC) == marks)
        continue;
      near = bonus + n_.close_m > score;
    }
    if (free_choice && !near && marks != other_team) continue;
    if (Ask<bool>(pes_fn_140630D50, marker_, asked_, man, n4_)) continue;

    // Take him over from the one next to the asker, when that one is further from him
    bool hand_over = false;
    if (loose != 0) {
      hand_over = man == neighbour;
      if (my_team == other_team && nearest == i && n_.handover_m > score) {
        if (neighbour >= kPlayers || man == neighbour) {
          hand_over = true;
        } else {
          const int32_t his = Ask<int32_t>(pes_fn_1404587B0, neighbour);
          const uint64_t where = team_record + int64_t(his) * 12 + 0x4B4C;
          float dx = At<float>(spot + 0x1C), dz = At<float>(spot + 0x24);
          dx -= At<float>(where) * way;
          dz -= At<float>(where + 8) * way;
          const uint64_t mine = Body(man);
          const float mx = At<float>(mine + 0x55C) * way, mz = At<float>(mine + 0x564) * way;
          const uint64_t theirs = Body(neighbour);
          const float tx = At<float>(theirs + 0x55C) * way, tz = At<float>(theirs + 0x564) * way;
          const float apart = std::fabs(std::sqrt(dz * dz + dx * dx) - score);
          if (apart > n_.handover_apart_m) {
            const float sx = At<float>(spot + 0x1C), sz = At<float>(spot + 0x24);
            if (Sq(tz - sz) + Sq(tx - sx) > Sq(mz - sz) + Sq(mx - sx)) hand_over = true;
          }
        }
      }
    }
    const float spot_x = At<float>(spot + 0x1C);
    if (spot_x > line && std::fabs(spot_x - line) > past_line && !near) continue;
    if (hand_over) bonus += n_.kept_bonus;
    score -= bonus;
    if (score > At<float>(tuning + 0x38)) continue;
    if (hand_over) bonus += n_.handover_bonus;

    const uint64_t body = Body(man);
    const float qx = At<float>(spot + 0x1C), qz = At<float>(spot + 0x24);
    float at_now[3] = {At<float>(body + 0x55C), At<float>(body + 0x560), At<float>(body + 0x564)};
    for (float& v : at_now) v *= way;
    float away = std::sqrt(Sq(at_now[2] - qz) + Sq(at_now[0] - qx));
    if (neighbour == man && hand_over && n_.both_close_m > score && n_.both_close_m > away) score += -n_.both_close_bonus;

    const float to_ball = std::sqrt(Sq(qz - ball_z) + Sq(qx - ball_x));
    const float ball_frames = to_ball / reach, his_frames = away / reach;
    const float kept_frames = At<int32_t>(orders_ + int64_t(n4_) * 4 + 0x28) == i ? Fps() / n_.kept_time_share : 0.0f;
    bool in_time = true;
    if (kept_frames + ball_frames > his_frames) {
      const float late = std::fabs(his_frames - ball_frames);
      if (late > Fps() / n_.time_share - kept_frames) in_time = false;
    }
    if (At<int32_t>(team_record + 0x4B48) == int32_t(man) && ball_x > way * n_.ball_ahead_m + seen_x) continue;
    if (in_time) {
      float out[4];
      away -= bonus;
      float turn = At<float>(Ask<uint64_t>(pes_fn_140439E50, Address(out), Address(at_now), spot + 0x1C));
      if (0.0f > turn) turn += n_.full_deg;
      else if (turn >= n_.full_deg) turn -= n_.full_deg;
      turn -= attack[0];
      if (std::fabs(turn) > n_.half_deg) turn -= (0.0f > turn ? -1.0f : 1.0f) * n_.full_deg;
      const float limit = n_.turn_square_deg > std::fabs(turn) && loose == 0 ? n_.turn_near_m : At<float>(tuning + 0x3C);
      if (away > limit) continue;
    }
    if (Ask<bool>(pes_fn_140630780, marker_, asked_, n4_, man, orders_ + 20)) score += n_.poor_penalty;
    const int doing = At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), man) + 1);
    if (!((doing >= n_.free_state && doing <= n_.free_state_to) || doing == n_.free_state_also)) score += n_.busy_penalty;
    if (best <= score || std::isnan(score) || std::isnan(best)) continue;
    best = score;
    result = i;
  }
  return result;
}

// (orders, marker, asked, place) -> man of the team, or 255
void PickMan(PesState& s) {
  constexpr uint64_t kBelow = 0x208;  // eight registers and 0x1C8 bytes
  const uint64_t orders = s.gpr[RCX], marker = s.gpr[RDX], asked = s.gpr[R8];
  const int32_t place = int32_t(s.gpr[R9]);
  s.gpr[RSP] -= kBelow;
  const int man = Pick(s, orders, marker, asked, place).Run();
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = uint32_t(man);
}

}  // namespace

PES_REPLACE_ANSWERS(14062E240, PickMan, 4)
