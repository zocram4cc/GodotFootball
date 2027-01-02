#include "pes_match_answers.hpp"

#include <utility>
#include <vector>

#include "pes_match_addresses.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_flow.hpp"
#include "pes_match_process.hpp"
#include "pes_match_real.hpp"
#include "pes_match_sound.hpp"

void pes_fn_141B4B560(PesState& s);

namespace {

std::vector<uint32_t> g_answers;
bool g_listens = true;

// PES's menus are not here, so this program gives their answers, in the place of the mode controller (a listener of the frame): it hears what the
// match's owner asks (the word a 0x1060001 carries) and sends the answer at its next tick. Before a restart the owner asks for the game plan
// (0x105001C; 0x105001E is the plan, left as it is), then reports "ready" (0x105001F), which the menu 0x1412F7660 answers with "go" (0x1050020).
// Before a shoot-out (its state 0x14) it asks for the order of the kickers (0x105002B) and goes on once that stands (0x105002F). RE-APPROX: read in
// the instructions, not seen in a run yet.
constexpr uint64_t kModeController = 0x14149B870, kMessageData = 0x10, kContextQueue = 8;
constexpr uint32_t kTick = 2, kRelayed = 0x1060001;
// In a break "ready" is not answered at once: the menu is shown until somebody goes on (PressContinue).
constexpr uint32_t kReady = 0x105001F;
constexpr struct { uint32_t asked, answer; } kMenuAnswers[] = {{0x105001C, 0x105001E}, {kReady, kCloseBreakMenu}};
constexpr uint32_t kWhoKicks = 0x105002B;  // before a shoot-out, asked without the relay; the order stays the game plan's.
// Between kicks PES sends the word again; an answer then would choose anew and leave one man a side.
constexpr uint8_t kShootOut = 0x14;  // the owner's state that waits for it
constexpr uint64_t kNoText_bytes = 1, kPlanChoice_bytes = 0x10;  // the end of an empty text; what 0x1050012 carries: who opened the plan, and where
constexpr uint64_t kSoundLoad = 0x141485170;  // a step of PES's thread that loads the cue sheets (0x14148DC30)
constexpr uint64_t kSoundTick = 0x1414814E0;  // PES's main loop calls it once a frame (0x1403FF860): it opens the cue sheets asked for, and sets levels
constexpr uint64_t kSound = 0x14147F6D0;
constexpr uint32_t kLoadSounds = 0x10B0001, kSoundsLoaded = 0x10B0002;

// Sends messages whose data are zeros from inside a listener's call, as PES's listeners do: into the queue of the context they are called with.
void SendFrom(PesState& s, uint64_t context, const std::vector<uint32_t>& messages, uint64_t data_bytes = kNoText_bytes) {
  static const uint8_t kZeros[kPlanChoice_bytes] = {};
  constexpr uint64_t kCall_bytes = 0x40, kData = 0x28, kDataSize = 0x30;  // the callee's fifth and sixth argument, above its return address
  const uint64_t queue = At<uint64_t>(context + kContextQueue);
  s.gpr[RSP] -= kCall_bytes;
  for (uint32_t message : messages) {
    s.gpr[RCX] = queue, s.gpr[RDX] = message, s.gpr[R8] = s.gpr[R9] = 0;
    s.wr(s.gpr[RSP], 0, 8), s.wr(s.gpr[RSP] + kData, reinterpret_cast<uint64_t>(kZeros), 8), s.wr(s.gpr[RSP] + kDataSize, data_bytes, 8);
    pes_fn_141B4B560(s);
  }
  s.gpr[RSP] += kCall_bytes;
}
void StandInModeController(PesState& s) {  // (listener, context, message)
  const uint64_t context = s.gpr[RDX], message = s.gpr[R8];
  const uint32_t word = At<uint32_t>(message);
  if (word == kRelayed)
    for (const auto& a : kMenuAnswers)
      if (At<uint32_t>(message + kMessageData) == a.asked && !(a.asked == kReady && InBreak())) g_answers.push_back(a.answer);
  if (word == kWhoKicks && !BesideReal() && At<uint8_t>(At<uint64_t>(kMatchOwner) + kOwnerState) == kShootOut) g_answers.push_back(kKickersChosen);
  if (word == kTick) {
    SendFrom(s, context, std::exchange(g_answers, {}));
    SendFrom(s, context, CoachMessages(), kPlanChoice_bytes);
  }
  s.gpr[RAX] = 0;
}
// The answer for PES's sound listener where it cannot run: a state saved while it did not has missed the match that stands. Before the walk-out the owner tells it to load the match's sounds (0x10B0001) and waits until it
// says they are there (0x10B0002, 0x14147F3D0).
void StandInSoundListener(PesState& s) {  // (listener, context, message)
  static bool asked = false;
  const uint32_t word = At<uint32_t>(s.gpr[R8]);
  if (word == kLoadSounds) asked = true;
  if (word == kTick && std::exchange(asked, false)) SendFrom(s, s.gpr[RDX], {kSoundsLoaded});
  s.gpr[RAX] = 0;
}

}  // namespace

void SendToMatch(uint32_t message) { g_answers.push_back(message); }

void StepSounds() {
  if (g_listens) TellMarks(CallPes), Run({kSoundLoad, 0, 0}), Run({kSoundTick, 0, 0});
}
bool AnswersWait() { return !g_answers.empty(); }
void SetSoundListenerRuns(bool runs) { g_listens = runs; }
bool SoundListenerRuns() { return g_listens; }

static bool g_menus_run = false;
void LetMenusRun() { g_menus_run = true; }

void (*AnswerListener(uint64_t va))(PesState&) {
  if (va == kModeController && !g_menus_run) return StandInModeController;
  if (va == kSound && !g_listens) return StandInSoundListener;
  return nullptr;
}
