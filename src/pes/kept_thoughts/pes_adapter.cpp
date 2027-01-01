// What the man on the ball has thought so far: up to 25 kinds of thought, which were thought this time and in what order, and the answer of each.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "../translated/pes_dispatch.hpp"

void pes_fn_14063C9F0(PesState& s);
void pes_fn_142119D20(PesState& s);
void pes_fn_14210E200(PesState& s);
void pes_fn_14063A490(PesState& s);
void pes_fn_14210E5F0(PesState& s);
void pes_fn_140431710(PesState& s);
void pes_fn_142111DA0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr int kKinds = 25;  // and the number that stands for no thought
constexpr int8_t kNotThought = -1;

struct Answer {
  int32_t is_good;  // INF: 0 or 1, the first byte
  int32_t kind;
  uint64_t unknown_08, unknown_10;
  int32_t unknown_18;
};
constexpr uint64_t kAnswerBytes = 28;
constexpr uint64_t kOrder = 0x04, kPlaces = 0x68, kAnswers = 0x84;  // behind the count

struct Place {
  float along, up, across;
};

void AnswerYes(PesState& s, bool yes) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(yes); }
int8_t& PlaceOf(uint64_t kept, int64_t kind) { return At<int8_t>(kept + kPlaces + kind); }
int KindGiven(const PesState& s, int which) { return int32_t(s.gpr[which]); }

void ClearAnswer(uint64_t at) {
  std::memset(reinterpret_cast<void*>(at), 0, kAnswerBytes);
  At<int32_t>(at + offsetof(Answer, kind)) = kKinds;
}
void EmptyAnswer(PesState& s) { ClearAnswer(s.gpr[RCX]); }
void EmptyAnswerGiven(PesState& s) {
  ClearAnswer(s.gpr[RCX]);
  s.gpr[RAX] = s.gpr[RCX];
}

void ForgetAll(uint64_t kept) {
  At<int32_t>(kept) = 0;
  std::memset(reinterpret_cast<void*>(kept + kPlaces), 0xFF, kKinds);
}
void StartAnew(PesState& s) { ForgetAll(s.gpr[RCX]); }
void StartAnewWithAnswers(PesState& s) {
  const uint64_t kept = s.gpr[RCX];
  ForgetAll(kept);
  for (int kind = 0; kind < kKinds; ++kind) ClearAnswer(kept + kAnswers + kind * kAnswerBytes);
}
// Notes that a kind is thought of now. No when it was already. (the thoughts, the kind)
void NoteKind(PesState& s) {
  const uint64_t kept = s.gpr[RCX];
  const int kind = KindGiven(s, RDX);
  if (kind >= kKinds || PlaceOf(kept, kind) >= 0) return AnswerYes(s, false);
  const int32_t place = At<int32_t>(kept)++;
  At<int32_t>(kept + kOrder + 4 * int64_t(place)) = kind;
  PlaceOf(kept, kind) = int8_t(place);
  AnswerYes(s, true);
}
void WasThought(PesState& s) {
  const int kind = KindGiven(s, RDX);
  AnswerYes(s, kind < kKinds && PlaceOf(s.gpr[RCX], kind) >= 0);
}
// Was one kind thought before the other? One not thought comes last. (the thoughts, one, the other)
void WasThoughtBefore(PesState& s) {
  const uint64_t kept = s.gpr[RCX];
  const int one = KindGiven(s, RDX), other = KindGiven(s, R8);
  if (one >= kKinds) return AnswerYes(s, false);
  if (other >= kKinds) return AnswerYes(s, true);
  const auto place = [&](int kind) { return PlaceOf(kept, kind) < 0 ? int8_t(kKinds) : PlaceOf(kept, kind); };
  AnswerYes(s, place(one) < place(other));
}
// (the thoughts, n) -> the kind thought n-th, or 25
void KindAt(PesState& s) {
  const uint32_t nth = uint8_t(s.gpr[RDX]);
  s.gpr[RAX] = nth < At<uint32_t>(s.gpr[RCX]) ? At<uint32_t>(s.gpr[RCX] + kOrder + 4 * nth) : uint32_t(kKinds);
}
void AnswerOfKind(PesState& s) {
  constexpr uint64_t kNone = 0x1435425D8;
  const int kind = KindGiven(s, RDX);
  s.gpr[RAX] = kind >= kKinds ? kNone : s.gpr[RCX] + kAnswers + kind * int64_t(kAnswerBytes);
}
// (the thoughts, the kind, an answer): keeps it under that kind
void KeepAnswer(PesState& s) {
  const int kind = KindGiven(s, RDX);
  if (kind >= kKinds) return;
  const uint64_t at = s.gpr[RCX] + kAnswers + kind * int64_t(kAnswerBytes);
  std::memcpy(reinterpret_cast<void*>(at), reinterpret_cast<const void*>(s.gpr[R8]), kAnswerBytes);
  At<int32_t>(at + offsetof(Answer, kind)) = kind;
}

// One thought: its answer, the frame it was thought in and where the ball was then.
constexpr uint64_t kItsAnswer = 0x0C, kItsFrame = 0x28, kItsBall = 0x2C, kItsState = 0x38;
enum { kIdle = 0, kAsked = 1, kThought = 2 };
void Reset(uint64_t thought, int state) {
  At<int32_t>(thought + kItsState) = state;
  ClearAnswer(thought + kItsAnswer);
  At<int32_t>(thought + kItsFrame) = -1;
  At<Place>(thought + kItsBall) = {0.0f, -1.0f, 0.0f};
}
void ResetToIdle(PesState& s) { Reset(s.gpr[RCX], kIdle); }
void AskAgain(PesState& s) { Reset(s.gpr[RCX], kAsked); }
// Thinks it, if it was asked. (the thought, what he knows)
void ThinkIfAsked(PesState& s) {
  const StackRoom room(s, 0x28);
  constexpr uint64_t kThink = 0x10, kScene = 0x20, kSceneFrame = 0x04, kSceneBall = 0x40;
  const uint64_t thought = s.gpr[RCX], knows = s.gpr[RDX];
  if (At<int32_t>(thought + kItsState) != kAsked) return;
  CallFromPesFrame(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(thought) + kThink)).fn, thought, thought + kItsAnswer, knows);
  const uint64_t scene = At<uint64_t>(knows + kScene);
  At<Place>(thought + kItsBall) = At<Place>(scene + kSceneBall);
  At<int32_t>(thought + kItsFrame) = At<int32_t>(scene + kSceneFrame);
  At<int32_t>(thought + kItsState) = kThought;
}

// What he knows, put together from its parts. (room, his record, the match's AI, fourth, and four on the stack)
void WhatHeKnows(PesState& s) {
  const uint64_t out = s.gpr[RCX], record = s.gpr[RDX], in = s.gpr[RSP];
  const uint64_t parts[] = {s.gpr[R8], At<uint64_t>(record + 0x38), At<uint64_t>(record + 0x30), At<uint64_t>(in + 0x40), s.gpr[R9], At<uint64_t>(in + 0x28),
                            At<uint64_t>(in + 0x30), At<uint64_t>(in + 0x38)};
  std::memcpy(reinterpret_cast<void*>(out), parts, sizeof parts);
  s.gpr[RAX] = out;
}

// His brain at the start of a tick: what he saw is brought up to date, and he thinks on or starts anew. (the brain, what he knows)
void StartOfTick(PesState& s) {
  constexpr uint64_t kSeen = 0x1C, kThinks = 0x10, kPlan = 0x78, kLastKind = 0x4180, kLastDetail = 0x41BC, kLastAnswer = 0x4204;
  constexpr int kWithDetail = 27;
  constexpr uint32_t kFirst = 14;
  const uint64_t brain = s.gpr[RCX], knows = s.gpr[RDX], seen = At<uint64_t>(knows + 0x38);
  StackRoom room(s, 0x28);
  CallFromPesFrame(s, pes_fn_14063C9F0, brain + kSeen, seen, At<uint32_t>(knows + 4));
  if (At<int32_t>(brain + kLastKind) == kWithDetail && At<uint32_t>(brain + kLastDetail) - kFirst > 2u) ClearAnswer(brain + kLastAnswer);
  const bool thinks = CallFromPesFrame<bool>(s, pes_fn_14210E200, knows, 0);
  At<uint8_t>(brain + kThinks) = thinks;
  if (thinks) room.JumpTo(pes_fn_14063A490, brain + kPlan, At<uint64_t>(knows + 0x38), brain + kSeen);
  else room.JumpTo(pes_fn_14210E5F0, brain);
}
void StartOver(PesState& s) {
  constexpr uint64_t kRest = 0x4228;
  const uint64_t brain = s.gpr[RCX];
  StackRoom room(s, 0x28);
  CallFromPesFrame(s, pes_fn_14210E5F0, brain);
  room.JumpTo(pes_fn_142111DA0, brain + kRest);
}
// The order he decided on goes to where the game takes it from; without one, that place is emptied. (the brain, -, his record)
void HandOverOrder(PesState& s) {
  constexpr uint64_t kDecided = 0x417C, kOrderPlace = 0x13A8;
  constexpr int kNoDetail = 151, kNobody = 255;
  const uint64_t decided = s.gpr[RCX] + kDecided, order = s.gpr[R8] + kOrderPlace;
  StackRoom room(s, 0x28);
  CallFromPesFrame(s, pes_fn_140431710, order, decided);
  if (At<uint8_t>(decided) != 0) {
    room.JumpTo(pes_fn_140431710, order, decided);
    return;
  }
  const auto clear = [&](uint64_t from, int bytes) { std::memset(reinterpret_cast<void*>(order + from), 0, bytes); };
  clear(0x00, 1), clear(0x04, 20), clear(0x20, 2), clear(0x24, 12), clear(0x34, 9), clear(0x44, 6), clear(0x54, 3);
  At<float>(order + 0x18) = At<float>(order + 0x50) = -1.0f;
  At<int32_t>(order + 0x1C) = At<int32_t>(order + 0x4C) = kNobody;
  At<int32_t>(order + 0x30) = 2;
  At<int32_t>(order + 0x40) = kNoDetail;
}

}  // namespace

PES_REPLACE_ANSWERS(142119D00, EmptyAnswerGiven, 8, {s.gpr[RCX], 28})
PES_REPLACE(142119D20, EmptyAnswer, {s.gpr[RCX], 28})
PES_REPLACE(14211EE90, StartAnew, {s.gpr[RCX], 0x84})
PES_REPLACE(14211EE30, StartAnewWithAnswers, {s.gpr[RCX], 0x84 + 25 * 28})
PES_REPLACE_ANSWERS(14211EE00, NoteKind, 1, {s.gpr[RCX], 0x84})
PES_REPLACE_ANSWERS(14211EF60, WasThought, 1)
PES_REPLACE_ANSWERS(14211EF80, WasThoughtBefore, 1)
PES_REPLACE_ANSWERS(14211EF40, KindAt, 4)
PES_REPLACE_ANSWERS(14211EF20, AnswerOfKind, 8)
PES_REPLACE(14211F050, KeepAnswer, {s.gpr[RCX], 0x84 + 25 * 28})
PES_REPLACE(14211EFD0, ResetToIdle, {s.gpr[RCX], 0x3C})
PES_REPLACE(14211F010, AskAgain, {s.gpr[RCX], 0x3C})
PES_REPLACE(14211EEC0, ThinkIfAsked, {s.gpr[RCX], 0x3C})
PES_REPLACE_ANSWERS(14211ED10, WhatHeKnows, 8, {s.gpr[RCX], 64})
PES_REPLACE(142110C90, StartOfTick, {s.gpr[RCX] + 0x10, 1}, {s.gpr[RCX] + 0x4204, kAnswerBytes})
PES_REPLACE(142101910, StartOver)
PES_REPLACE(142110BF0, HandOverOrder, {s.gpr[R8] + 0x13A8, 0x57})
