// Where PES asks what a foot does to the ball: reads what contact.hpp asks for out of PES's match. Everything here knows PES's calling convention and
// addresses; nothing else in this directory does.
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "contact.hpp"

namespace {

using namespace pes::kick;
using namespace pes::kick_contact;
using pes::At;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
template <typename T>
T OnStack(const PesState& s, int argument) {
  return At<T>(s.gpr[RSP] + 8 * argument);
}

// (velocity, spin, push normal, normal, the ball's velocity, the body's, along, back, body, spin kept, the ball's spin in space)
void AnswerRebound(PesState& s) {
  const auto vector_on_stack = [&](int argument) { return At<const Vec3>(OnStack<uint64_t>(s, argument)); };
  const Surface surface = {.push_normal = At<const Vec3>(s.gpr[R8]),
                           .normal = At<const Vec3>(s.gpr[R9]),
                           .velocity = vector_on_stack(6),
                           .along = OnStack<float>(s, 7),
                           .back = OnStack<float>(s, 8),
                           .body = OnStack<float>(s, 9),
                           .spin = OnStack<float>(s, 10)};
  const Movement ball = Rebound({vector_on_stack(5), vector_on_stack(11)}, surface);
  At<Vec3>(s.gpr[RCX]) = ball.velocity, At<Vec3>(s.gpr[RDX]) = ball.spin;
}

// (velocity meant, spin meant, turn, lift, speed, place, velocity, spin)
void AnswerStrike(PesState& s) {
  const Stray stray = {.turn = s.x_f32(2), .lift = s.x_f32(3), .speed = OnStack<float>(s, 5), .place = At<const Place>(OnStack<uint64_t>(s, 6))};
  const uint64_t velocity = OnStack<uint64_t>(s, 7), spin = OnStack<uint64_t>(s, 8);
  const Movement ball = Strike({At<const Vec3>(s.gpr[RCX]), At<const Vec3>(s.gpr[RDX])}, stray);
  At<Vec3>(velocity) = ball.velocity, At<Vec3>(spin) = ball.spin;
}

// PES keeps a Choice in another order here.
struct ChoiceAsked {
  int32_t kind, height_band, on_the_run, direction;
};

// (side and height, ball, choice, his running)
void AnswerMostOffCentre(PesState& s) {
  const auto& chosen = At<const ChoiceAsked>(s.gpr[R8]);
  const Ball& ball = At<const Ball>(s.gpr[RDX]);
  const Technique& technique = TechniqueOf(chosen.kind);
  const Vec3 movement = MovementOf(ball, 1);
  const Miss most = MostOffCentre({.on_the_run = chosen.on_the_run != 0,
                                   .running = s.x_f32(3),
                                   .swing = technique.swing,
                                   .part = technique.part,
                                   .direction = Direction(chosen.direction),
                                   .height_band = chosen.height_band,
                                   .ball_hop = HopOf(StepsPerSecond() * movement.y, ball.track.sample[1].position.y),
                                   .ball_speed = KmhOf(FlatLength(MovementOf(ball, 2)))});
  At<Place>(s.gpr[RCX]) = {most.side, most.height, 0};
}

}  // namespace

#define ON_STACK(nth) At<uint64_t>(s.gpr[RSP] + 8 * nth)
PES_REPLACE(140875170, AnswerRebound, {s.gpr[RCX], sizeof(Vec3)}, {s.gpr[RDX], sizeof(Vec3)})
PES_REPLACE(140720AE0, AnswerStrike, {ON_STACK(7), sizeof(Vec3)}, {ON_STACK(8), sizeof(Vec3)})
PES_REPLACE(140840130, AnswerMostOffCentre, {s.gpr[RCX], sizeof(Place)})
