// PES's world object's table accessors, run in place. 0x140A48910 (anime) and 0x140A48A10 (man) answer the VA of the
// record an entry names, and fall back to entry 0 past the table's count, as PES does. GF's readers of the two tables
// run them on the world window.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "onthepitch/pesteamconcepts.hpp"
#include "onthepitch/pesworldrecord.hpp"
#include "onthepitch/pesanimechain.hpp"
#include "onthepitch/pesball.hpp"
#include "pes/translated/pes_dispatch.hpp"
#include "pes/translated/translated.hpp"
#include "pes_state.hpp"
#include "onthepitch/pestrapactor.hpp"
#include "pes_dispatch.hpp"

namespace pes {
namespace {

// A call's state over the world window: G's VA in rcx is the caller's job; the image global that holds G is a segment,
// and the stack is the window's own (kStackVa), so a call never reaches outside GF's bytes.
void Bind(PesState& s, uint8_t* world) {
  s.mem.window.base = kWorldWindowVa;
  s.mem.window.size = kWorldBytes;
  s.mem.window.rw = world;
  s.mem.segs.push_back(PesMem::Seg{kWorldGlobalVa, std::vector<uint8_t>(sizeof(uint64_t))});
  std::memcpy(s.mem.segs.back().bytes.data(), &kWorldWindowVa, sizeof(uint64_t));
  s.gpr[4] = kStackVa + kStackBytes;
}

PesState NewCall(uint8_t* world) {
  PesState s;
  Bind(s, world);
  return s;
}

// rcx = G (the window's base VA), edx = the slot index. An int argument in edx zero-extends into rdx; the answer is rax.
uint64_t Answer(void (*accessor)(PesState&), uint8_t* world, int index) {
  PesState s = NewCall(world);
  s.gpr[1] = kWorldWindowVa;
  s.gpr[2] = static_cast<uint32_t>(index);
  accessor(s);
  return s.gpr[0];
}

uint8_t* InWindow(uint8_t* world, uint64_t va) {
  if (va < kWorldWindowVa || va >= kWorldWindowVa + kWorldBytes) return nullptr;
  return world + (va - kWorldWindowVa);
}

// PES's man accessor 0x140A48A10 answers the table entry unchecked (a slot past the table reads entry 0), and PesWorld binds every
// entry (BindSlot, BindOfficial): an answer outside the window is a table nobody bound, never a record to run on. Stop there rather
// than hand the callers a null they would read through.
uint8_t* BoundRecord(uint8_t* world, uint64_t va) {
  uint8_t* record = InWindow(world, va);
  if (record == nullptr) {
    std::fprintf(stderr, "PesWorld: the man table answered 0x%llx, outside the window: the slot was never bound\n",
                 static_cast<unsigned long long>(va));
    std::abort();
  }
  return record;
}

// PES's bearing 0x140439EF0 on the window: rcx = from, rdx = to, the heading in xmm0 (coincident reads 0, else the fold
// of atan2(to.x - from.x, to.z - from.z)). The points are read in place; the stack is the scratch's.
float RunBearing(uint8_t* world, uint64_t fromVa, uint64_t toVa) {
  PesState s = NewCall(world);
  s.gpr[1] = fromVa;
  s.gpr[2] = toVa;
  s.gpr[4] = kScratchVa + kScratchBytes;
  ::pes_fn_140439EF0(s);
  return s.x_f32(0);
}
// The trap world's calls over the match's PES memory (MemoryCall) run on that memory's stack: a frame of `bytes` at its top. The window's own
// stack (kStackBytes, 8 KB) is too small for the runner 0x141AFC4A0's scratch frame (a 0x8010-byte memset): a frame there overruns the trap
// images below the stack (the slots' P blocks; found 17-11 on the match: slot 21's P+0 was zeroed by slot 0's driver call).
uint64_t MemoryFrame(uint64_t bytes) { return PesMemory::kStackVa + PesMemory::kStackBytes - bytes; }

}  // namespace

void PesWorld::BindCall(::PesState& call) { Bind(call, Bytes()); }

PesWorld::~PesWorld() = default;

void PesWorld::BindMemory(PesMemory& memory) {
  if (heap_) throw std::runtime_error("PesWorld: the heap exists before the binding to the match's PES memory");
  // The window's bytes move into the memory's own storage (per match). The window holds VAs only (no host pointers), so the copy is valid
  // at the new base. The heap becomes the memory's: the trap world's allocations and the anime engine's are one allocator.
  PesWorldImage* host = image_.release();
  uint8_t* storage = memory.AddWindow(kWorldWindowVa, sizeof(PesWorldImage));
  std::memcpy(storage, host, sizeof(PesWorldImage));
  delete host;
  image_.reset(reinterpret_cast<PesWorldImage*>(storage));
  image_.get_deleter().owned = false;
  heap_.reset(&memory.Heap());
  heap_.get_deleter().owned = false;
  memory_ = &memory;
  memory.Write64(kWorldGlobalVa, kWorldWindowVa);  // G's global holds the window's VA: the image's global, once per match
  // Each on-pitch slot's X is built by PES's own constructor FUN_14091E9F0 over the match's memory, as FUN_1409211E0 builds it
  // (rcx = X, rdx = side, r8 = slot). The ctor stores X into PES's slot table, which the presser reads. The proven captures took
  // side 0, slots 0..5 (pid1858437 seq353..358).
  for (int side = 0; side < kSideCount; ++side) {
    for (int slot = 0; slot < kSlotsPerSide; ++slot) {
      PesState s = MemoryCall();
      s.gpr[1] = SlotObjectVa(side * kSlotsPerSide + slot);
      s.gpr[2] = static_cast<uint64_t>(side);
      s.gpr[8] = static_cast<uint64_t>(slot);
      ::pes_fn_14091E9F0(s);
    }
  }
}

PesState PesWorld::MemoryCall() {
  if (!memory_) throw std::runtime_error("PesWorld: the engine chain's call needs the match's PES memory (BindMemory)");
  PesState s = memory_->NewCall();
  s.mem.services.push_back(PesMem::Window{kWorldWindowVa, kWorldBytes, nullptr, Bytes()});  // G's window, by VA
  return s;
}

PesWorld::ClearAnswer PesWorld::RunClearUnit(int side, uint32_t carrierSlot) {
  uint8_t* unit = UnitObject(side);
  StoreU32(Carrier(side), kBpUnitInfoOffset + kUnitSlotOffset, carrierSlot);
  std::memset(unit + kUnitObjectBytes, 0, kAnswerBytes);
  PesState s = NewCall(Bytes());
  s.gpr[2] = CarrierVa(side) + kClearAnswerOffset;     // rdx: the answer record
  s.gpr[8] = CarrierVa(side) + kUnitObjectOffset;      // r8: the unit
  ::pes_fn_142109EB0(s);
  ClearAnswer answer;
  answer.type = LoadU32(Carrier(side), kClearAnswerOffset);
  answer.angle_deg = LoadF32(Carrier(side), kClearAnswerOffset + kAnswerAngleOffset);
  return answer;
}

bool PesWorld::RunDangerBuilder(int side, const PesDangerExternals& ext) {
  if (!heap_) heap_.reset(new PesHeap());
  PesState s = NewCall(Bytes());
  heap_->Attach(s);
  AttachImageTables(s);
  for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  // The call frame of 0x142110D30's call: the return address, then (past the 0x20 shadow) the fifth argument (the carrier
  // team's record, unused by the builder) and the sixth (BP+0x18, the refresh flags).
  const uint64_t bp = CarrierVa(side);
  const uint64_t entry = kStackVa + kStackBytes - kDangerFrameBytes;
  s.wr(entry, 0, 8);
  s.wr(entry + kDangerArg5Offset, SideVa(side), 8);
  s.wr(entry + kDangerArg6Offset, LoadU32(Carrier(side), kBpFlagsOffset), 4);
  s.gpr[4] = entry;
  s.gpr[1] = bp + kBpImageAOffset;       // rcx: imageA
  s.gpr[2] = CtxVa(side);                // rdx: the side's ctx (+0x18 MA, +0xE0 E)
  s.gpr[8] = bp + kBpUnitInfoOffset;     // r8: the unit info
  s.gpr[9] = bp + kBpStateOffset;        // r9: the state
  s.mem.wlog = ext.writeLog;
  ::pes_fn_142119390(s);
  return ClearDanger(side);
}

void PesWorld::SetUnitList(int side, const std::vector<WalkEntry>& list) {
  uint8_t* l = Carrier(side) + kBpListOffset;
  std::memset(l, 0, kListBytes);
  std::memset(l + kListRankOffset, kRankUnlisted, kWalkKindCount);
  StoreU32(l, 0, static_cast<uint32_t>(list.size()));
  for (std::size_t position = 0; position < list.size(); ++position) {
    const WalkEntry& entry = list[position];
    StoreU32(l, sizeof(uint32_t) * (1 + position), entry.kind);
    l[kListRankOffset + entry.kind] = static_cast<uint8_t>(position);
    std::memcpy(l + kListRecordOffset + kListRecordStride * entry.kind, entry.record.data(), kListRecordStride);
  }
}

void PesWorld::SetCarrierProfile(int side, uint32_t slot, uint64_t skillMask) {
  uint8_t* record = TeamInfoRecord(side);
  StoreU32(record, kSideIdOffset, static_cast<uint32_t>(side));
  for (uint32_t k = 0; k < kSlotsPerSide; ++k) StoreU32(record, kSideInfoIndexOffset + sizeof(uint32_t) * k, k);
  const std::size_t info = kSidePlayerInfoOffset + kSidePlayerInfoStride * (slot % kSlotsPerSide);
  std::memcpy(record + info + kSideSkillMaskOffset, &skillMask, sizeof skillMask);
  // The walk reads the taker from G's FIRST side table (0x14210F110: FUN_140A48A30(G, side) -> +0x7C), the side record, not the
  // team-info table the skill reads go through.
  // ponytail: the designated taker is the carrier: a set-piece decider is the taker; the writer is the restart set-up, undecoded
  // PES's dispatcher clears T+0x7C every tick and its MATCH_UP writer sets it for the defending side while the ball is live
  // (RunMatchUp), so the stand-in names the taker only in a stopped state, which is the only state the walk reads it in.
  if (LoadU32(MatchInfo(), kMiPlayStateOffset) != kMiPlayStateLive) StoreU32(SideRecord(side), kSideKickerOffset, slot);
}

// FUN_140A58F00(record, row): five 16-byte copies of row[0x00..0x50) to record +0x70..+0xC0, called by FUN_140922BC0 with the roster
// entry's row (entry +0x38). The caller's other stores (FUN_140922DD0, record +0x64, FUN_140A592B0) are not in GF's window.
void PesWorld::LoadRosterRow(int slot, const std::array<uint8_t, pes::kRosterRowBytes>& row) {
  std::memcpy(Block(slot) + kSlotRecordOffset + kSlotAbilityOffset, row.data(), row.size());
}

void PesWorld::StoreLiveAbility(int slot, uint32_t id, uint8_t base, const AbilityCells& cells) {
  uint8_t* block = Block(slot) + kSlotRecordOffset + kSlotAbilityOffset;
  block[id] = base;
  // 0x14092B849-0x14092B86D: the cells' product in PES's order (A2, A1, A3, A4, A5), 0x14092B890/0x14092B894: the base times it,
  // truncated (CVTTSS2SI) and read as a byte.
  const float product = cells.a2 * cells.a1 * cells.a3 * cells.a4 * cells.a5;
  const uint8_t value = static_cast<uint8_t>(static_cast<int64_t>(static_cast<float>(base) * product));
  if (value == block[id]) return;  // 0x14092B8B7: an unchanged byte is not written
  // 0x14092B8CF: the clamp bounds 0x1408CAF60(&lo, &hi, id) (lo at rcx, hi at rdx), answering 0 for an id past the table.
  PesState s = NewCall(Bytes());
  const uint64_t loVa = kScratchVa, hiVa = kScratchVa + 1;
  s.gpr[1] = loVa;
  s.gpr[2] = hiVa;
  s.gpr[8] = id;
  ::pes_fn_1408CAF60(s);
  if ((s.gpr[0] & 0xFF) == 0) return;  // 0x14092B8F3: the byte stays the roster's
  const uint8_t lo = *InWindow(Bytes(), loVa), hi = *InWindow(Bytes(), hiVa);
  block[id] = value > hi ? hi : (value < lo ? lo : value);  // 0x14092B8DD-0x14092B8F1
}

void PesWorld::RunCarrierUpdate(int side, uint32_t slot, const PesDangerExternals& ext) {
  if (!heap_) heap_.reset(new PesHeap());
  const uint64_t bp = CarrierVa(side);
  const auto call = [&](void (*fn)(::PesState&), uint64_t rcx, uint64_t r8) {
    PesState s = NewCall(Bytes());
    heap_->Attach(s);
    AttachImageTables(s);
    for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
    const uint64_t entry = kStackVa + kStackBytes - kDangerFrameBytes;
    s.wr(entry, 0, 8);
    s.gpr[4] = entry;
    s.gpr[1] = rcx;
    s.gpr[2] = CtxVa(side);
    s.gpr[8] = r8;
    s.mem.wlog = ext.writeLog;
    fn(s);
  };
  // The driver 0x142110C90 resets the block (0x14210E5F0: the state's constructor 0x14063A3B0, the previous kind 0x19, the proposal
  // records, the carrier manager and every kind object) when its unit goes inactive: a new carrier starts a fresh block, whose
  // counters then run from zero. The first call builds the block (0x14210D320, whose last call is that reset).
  if (!constructed_[side]) {
    RunCarrierConstruct(side, ext);
    stateReady_[side] = true;
  } else if (!stateReady_[side] || LoadU32(Carrier(side), kBpUnitInfoOffset + kUnitSlotOffset) != slot) {
    call(&::pes_fn_14210E5F0, bp, 0);
    stateReady_[side] = true;
  }
  call(&::pes_fn_14063C9F0, bp + kBpUnitInfoOffset, slot);                      // FUN_14063C9F0(unit info, ctx, slot)
  call(&::pes_fn_14063A490, bp + kBpStateOffset, bp + kBpUnitInfoOffset);       // FUN_14063A490(state, ctx, unit info)
  // The driver 0x142110D30 sets the previous kind before it calls the walk: the none word (0x142110F34), then the Dribble default
  // (0x142110F88) while the state's first word is 0.
  StoreU32(Carrier(side), kBpChosenKindOffset,
           LoadU32(Carrier(side), kBpStateOffset) == 0 ? kBpDefaultKind : kWalkNoKind);
  // ponytail: BP+0x18 (the builders' refresh flags) is all five bits in every capture (0x142117370 writes it, translated but
  // not run here: its inputs are the plan block's); a constant until that block is.
  StoreU32(Carrier(side), kBpFlagsOffset, kBpRefreshAll);
}

uint32_t PesWorld::RunWalk(int side, const PesDangerExternals& ext) {
  if (!heap_) heap_.reset(new PesHeap());
  PesState s = NewCall(Bytes());
  heap_->Attach(s);
  AttachImageTables(s);
  for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  const uint64_t entry = kStackVa + kStackBytes - kDangerFrameBytes;
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = CarrierVa(side);                    // rcx: BP
  s.gpr[2] = CarrierVa(side) + kUnitObjectOffset;  // rdx: {unit info VA, ctx VA}
  s.mem.wlog = ext.writeLog;
  ::pes_fn_14210F110(s);
  return static_cast<uint32_t>(s.gpr[0]);
}

void PesWorld::RunCarrierConstruct(int side, const PesDangerExternals& ext) {
  if (!heap_) heap_.reset(new PesHeap());
  PesState s = NewCall(Bytes());
  heap_->Attach(s);
  AttachImageTables(s);
  for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  const uint64_t entry = kStackVa + kStackBytes - kTurnFrameBytes;
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = CarrierVa(side);  // rcx: BP
  s.gpr[2] = static_cast<uint32_t>(side);
  s.mem.wlog = ext.writeLog;
  ::pes_fn_14210D320(s);
  constructed_[side] = true;
}

void PesWorld::RunTurnReference(int side, const PesDangerExternals& ext) {
  if (!heap_) heap_.reset(new PesHeap());
  const uint64_t bp = CarrierVa(side);
  PesState s = NewCall(Bytes());
  heap_->Attach(s);
  AttachImageTables(s);
  for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  const uint64_t entry = kStackVa + kStackBytes - kTurnFrameBytes;
  s.wr(entry, 0, 8);
  s.wr(entry + kTurnArg5Offset, bp + kBpImageAOffset, 8);  // imageA
  s.wr(entry + kTurnArg6Offset, bp + kBpPlanOffset, 8);    // the plan record
  s.wr(entry + kTurnArg7Offset, SideVa(side), 8);          // 0x140A48A30(G, side): the side record
  s.wr(entry + kTurnArg8Offset, bp + kBpProposalOffset, 8);
  s.gpr[4] = entry;
  s.gpr[1] = bp + kBpManagerOffset;
  s.gpr[2] = CtxVa(side);
  s.gpr[8] = bp + kBpUnitInfoOffset;
  s.gpr[9] = bp + kBpStateOffset;
  s.mem.wlog = ext.writeLog;
  ::pes_fn_14211D710(s);
}

void PesWorld::RunDribbleProposal(int side, uint32_t slot, const PesDangerExternals& ext) {
  // ponytail: the side record's T+0x10, T+0x2C and T+0x30 (the last Cross carrier and the two frame counters the Cross unit's start 0x14211AB10
  // gates on) stay 0 in the window. Live PES holds them (pid 2254416: T+0x10 = 18, T+0x2C/T+0x30 = 451/347 and rising per frame on one side);
  // their writer is not decoded (docs/ports/pes-port-TeamTick5.md, open item 2), so GF's Cross start has no cool-down.
  RunTurnReference(side, ext);  // 0x14211D710: ticks the carrier manager, writes BP+0x3380
  uint8_t* bp = Carrier(side);
  const uint64_t bpVa = CarrierVa(side);
  const uint64_t top = kStackVa + kStackBytes;
  const uint64_t stepInput = top - kStepInputBytes;      // S
  const uint64_t stepObject = top - kStepScratchBytes;   // the 72-byte object 0x14211ED10 fills, below S (16-aligned)
  const uint64_t entry = stepObject - kTurnFrameBytes;   // the call frame below both
  // One translated call on the window: the registers PES's driver passes, the stack arguments past the 0x20 shadow.
  const auto call = [&](void (*fn)(::PesState&), uint64_t rcx, uint64_t rdx, uint64_t r8, uint64_t r9, uint64_t arg5 = 0,
                        uint64_t arg6 = 0, uint64_t arg7 = 0, uint64_t arg8 = 0) {
    PesState s = NewCall(Bytes());
    heap_->Attach(s);
    AttachImageTables(s);
    for (const PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
    s.wr(entry, 0, 8);
    s.wr(entry + kTurnArg5Offset, arg5, 8);
    s.wr(entry + kTurnArg6Offset, arg6, 8);
    s.wr(entry + kTurnArg7Offset, arg7, 8);
    s.wr(entry + kTurnArg8Offset, arg8, 8);
    s.gpr[4] = entry;
    s.gpr[1] = rcx;
    s.gpr[2] = rdx;
    s.gpr[8] = r8;
    s.gpr[9] = r9;
    s.mem.wlog = ext.writeLog;
    fn(s);
    return static_cast<uint32_t>(s.gpr[0]);
  };
  PesState in = NewCall(Bytes());  // S: the slot, the output record BP+0x4258 and the ctx (CONFIRMED on seq16184)
  for (std::size_t off = 0; off < kStepScratchBytes; off += 8) in.wr(stepObject + off, 0, 8);
  in.wr(stepInput + kStepInputSlotOffset, slot, 4);
  in.wr(stepInput + kStepInputOutputOffset, bpVa + kBpStepOutputOffset, 8);
  in.wr(stepInput + kStepInputCtxOffset, CtxVa(side), 8);
  call(&::pes_fn_14211ED10, stepObject, stepInput, bpVa + kBpUnitInfoOffset, bpVa + kBpStateOffset, bpVa + kBpImageAOffset,
       bpVa + kBpPlanOffset, bpVa + kBpManagerOffset, SideVa(side));
  // The driver goes on only while the carrier is in neither of the two flag classes (0x140A6E320 of the anime class byte and of
  // the slot record's word +0x14); otherwise it runs 0x14210DD60.
  // ponytail: 0x14210DD60 (the flagged carrier's branch) is untranslated: GF leaves the proposal as it is for such a carrier.
  const int8_t animeClass = static_cast<int8_t>(AnimeRecord(static_cast<int>(slot))[1]);
  if ((call(&::pes_fn_140A6E320, static_cast<uint64_t>(static_cast<int64_t>(animeClass)), 0, 0, 0) & 0xFF) != 0 ||
      (call(&::pes_fn_140A6E320, LoadU32(Block(static_cast<int>(slot)) + kSlotRecordOffset, kSlotClassWordOffset), 0, 0, 0) & 0xFF) != 0)
    return;
  StoreU32(bp, kBpChosenKindOffset, kWalkNoKind);
  call(&::pes_fn_142119D20, bpVa + kBpAdoptedOffset, 0, 0, 0);
  if (LoadU32(bp, kBpStateOffset) != 0) return;
  const uint32_t kind = (call(&::pes_fn_140A638C0, CtxVa(side), slot, 0, 0) & 0xFF) != 0 ? kProposalKindTaker : kBpDefaultKind;
  call(&::pes_fn_1421102D0, bpVa, kind, stepObject, bpVa + kBpProposalOffset);
  std::memcpy(bp + kBpAdoptedOffset, bp + kBpProposalOffset, kProposalRecordBytes);
  StoreU32(bp, kBpChosenKindOffset, kBpDefaultKind);
}

// The chain's externals on a call: the image, the loader segments (lent: moved in, handed back by ReturnSegments, so the 4.9 MB is
// never copied) and the image globals that point at them. Returns how many segments the call held before.
static std::size_t LendExternals(PesState& s, PesTrapExternals& ext) {
  s.mem.flat = ext.image;
  s.mem.flat_base = ext.imageBase;
  s.mem.flat_size = ext.imageBytes;
  const std::size_t lent = s.mem.segs.size();
  for (PesTrapSegment& seg : ext.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, std::move(seg.bytes)});
  for (const PesMem::Window& w : ext.borrowed) s.mem.services.push_back(w);
  s.mem.Forget();
  for (const auto& [va, value] : ext.globals) s.mem.wr(va, value, 8);
  return lent;
}

static void ReturnSegments(PesState& s, PesTrapExternals& ext, std::size_t lent) {
  for (std::size_t i = 0; i < ext.segments.size(); ++i) ext.segments[i].bytes = std::move(s.mem.segs[lent + i].bytes);
}

PesTrapResult PesWorld::RunTrapKind0(int slot, const PesTrapRequest& request, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);

  // The dispatcher 0x1407A01C0 (kind <= 0): two bytes of the request go into the action, the first word of the request is
  // copied to the dispatcher's frame (r9), and the chain takes the other fields as stack arguments (6th: the out word's pointer).
  const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;  // rsp at the chain's entry: the return address slot
  const uint64_t action = PVa(slot) + kPActionOffset;
  const auto word = [&request](std::size_t off) { return LoadU32(request.bytes.data(), off); };
  const auto byte = [&request](std::size_t off) { return static_cast<uint64_t>(request.bytes[off]); };
  s.wr(action + kActionByte3DOffset, byte(kReqByte1DOffset), 1);
  s.wr(action + kActionByte3EOffset, byte(kReqByte21Offset), 1);
  s.wr(entry, 0, 8);
  s.wr(entry + kFrameRequestCopyOffset, word(kReqWord0Offset), 4);
  s.wr(entry + kFrameArg5Offset, word(kReqWord1Offset), 4);
  s.wr(entry + kFrameOutPtrOffset, entry + kFrameOutWordOffset, 8);
  s.wr(entry + kFrameArg7Offset, word(kReqWord3Offset), 4);
  s.wr(entry + kFrameArg8Offset, 0, 4);
  s.wr(entry + kFrameArg9Offset, byte(kReqByte1EOffset), 1);
  s.wr(entry + kFrameArg10Offset, byte(kReqByte1FOffset), 1);
  s.wr(entry + kFrameArg11Offset, byte(kReqByte20Offset), 1);
  s.wr(entry + kFrameArg12Offset, byte(kReqByte22Offset), 1);
  s.wr(entry + kFrameArg13Offset, byte(kReqFlagAOffset), 1);
  s.wr(entry + kFrameOutWordOffset, 0, 4);
  s.gpr[4] = entry;
  s.gpr[1] = action;                          // rcx: the Trap action
  s.gpr[2] = PVa(slot);                       // rdx: P
  s.gpr[8] = BallVa();                        // r8: the ball record
  s.gpr[9] = entry + kFrameRequestCopyOffset; // r9: the dispatcher's copy of the request
  s.mem.wlog = ext.writeLog;
  ::pes_fn_14079A470(s);
  ReturnSegments(s, ext, lent);
  PesTrapResult result;
  result.issued = (s.gpr[0] & 0xFF) != 0;
  result.out = static_cast<uint32_t>(s.mem.rd(entry + kFrameOutWordOffset, 4));
  return result;
}

// The ActionPassGet tick's window state: the constructed object's rows, built once per slot from
// pespassgetobject_stores.inc (PES's constructor 0x14091DAB0, gen_passgetobject.py). The tick keeps its route state in the
// object between calls, so a replay's overlay (the capture's object bytes) must be applied on a constructed object, not over
// zero bytes: an overlay-only run would lose the vtable cells and every pointer into the object.
namespace {
void BuildPassGetObject(pes::PesWorld& world, int slot) {
  uint8_t* object = world.PassGetObject(slot);
  for (const PassGetStore& row : kPassGetObjectStores) {
    // kind 1: a pointer into the object itself (the route objects' vtable cells); PES's constructor wrote its own VA there.
    const uint64_t value = row.kind == 1 ? pes::PesWorld::PassGetVa(slot) + row.value : row.value;
    std::memcpy(object + row.offset, &value, sizeof value);
  }
}
}  // namespace

void PesWorld::SetDispatchThrowStatic(bool on) { pes_dispatch_throw_handler = on ? [](uint64_t) {} : nullptr; }

// The tick on the window for `slot`: rcx = the object, rdx = pc, r8 = R, r9 = the u32 the caller passes by pointer.
// The per-slot objects are constructed once (BuildPassGetObject over the slot's bytes); every run after that reuses the object's state.
void PesWorld::ConstructPassGetObject(int slot) { BuildPassGetObject(*this, slot); }
void PesWorld::AttachImageRun(uint64_t va, std::vector<uint8_t> bytes) {
  imageRuns_.push_back({va, std::move(bytes)});
}


void PesWorld::RunPassGetTick(int slot, PesTrapExternals& ext) {
  if (LoadU64(PassGetObject(slot), 0) == 0) BuildPassGetObject(*this, slot);  // the vtable word is the constructor's first store
  PesState s = NewCall(Bytes());
  for (const ImageRun& run : imageRuns_) s.mem.img.push_back({run.va, run.bytes});
  const std::size_t lent = LendExternals(s, ext);
  const std::size_t entry = kStackVa + kStackBytes - 0x40;  // the call's frame: the return address slot
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = PassGetVa(slot);  // rcx: the action object
  s.gpr[2] = PassGetPcVa(slot);  // rdx: pc
  s.gpr[8] = PassGetRVa(slot);  // r8: the command record R
  s.gpr[9] = PassGetArgVa(slot);  // r9: the u32 the caller passes by pointer
  s.mem.wlog = ext.writeLog;
  s.mem.readLog = ext.readLog;
  ::pes_fn_14094E0E0(s);
  ReturnSegments(s, ext, lent);
}

PesPassGetResult PesWorld::RunPassGetAction(int slot, uint32_t actionId, PesTrapExternals& ext) {
  const int side = slot >= kSlotsPerSide ? 1 : 0;
  uint8_t* pc = PassGetPc(slot);
  std::memset(pc, 0, kPassGetPcBytes);
  StoreU32(pc, kPcIdOffset, static_cast<uint32_t>(slot));
  StoreU64(pc, kPcCtxOffset, CtxVa(side));
  StoreU64(pc, kPcPOffset, PVa(slot));
  uint8_t* arg = PassGetObject(slot) + PassGetArgVa(slot) - PassGetVa(slot);
  StoreU32(arg, 0, actionId);
  RunPassGetTick(slot, ext);
  // R is the AI's command record: it keeps what a tick did not write (the target, the words) until the next tick overwrites it, as
  // PES's A+0x874.. does between thinks.
  const uint8_t* r = PassGetR(slot);
  PesPassGetResult out;
  for (int k = 0; k < 3; ++k) std::memcpy(&out.target[k], r + kRTargetOffset + 4 * k, sizeof(float));
  for (int k = 0; k < 3; ++k) std::memcpy(&out.look[k], r + kRLookOffset + 4 * k, sizeof(float));
  out.commandId = LoadU32(r, kRCommandIdOffset);
  out.moveKind = LoadU32(r, kRMoveKindOffset);
  out.precise = LoadU32(r, kRPreciseOffset);
  out.speedClass = LoadU32(r, kRSpeedClassOffset);
  out.speedUse = r[kRSpeedUseOffset] != 0;
  std::memcpy(&out.speedKmh, r + kRSpeedKmhOffset, sizeof(float));
  out.routeResult = LoadU32(PassGetObject(slot), kPassGetResultOffset);
  return out;
}

PesKickRequest PesWorld::RunKickRequest(int slot, const PesKickOrder& order, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);

  // The Kick start's call (FUN_140724CC0 at 0x140724DEF): the request out (rcx), P (rdx), cmd (r8), the Kick object's byte
  // *(param_4+0x70) (r9), and the stack arguments: *(param_4+0x75), Kick+0x40, Kick+0x18 (a float), &Kick+0x28.
  // ponytail: the Kick object (FUN_140724CC0's param_1) does not exist in GF. Kick+0x18 holds the previous start's order +8 and
  // Kick+0x40 the frame stamp of the last start; with no previous start GF passes this order's +8 and the current match frame, and
  // the three request bytes the Kick object's +0x70 / +0x75 / +0x28 feed are 0, as in all 15 captures. Remove when the Kick action
  // object (vtable 0x1425E2358) is ported.
  const uint64_t entry = kStackVa + kStackBytes - kKickFrameBytes;
  const uint64_t requestVa = entry + kKickRequestFrameOffset, cmdVa = entry + kKickCmdFrameOffset,
                 recordVa = entry + kKickRecordFrameOffset, arg8Va = entry + kKickArg8WordFrameOffset;
  s.wr(entry, 0, 8);
  s.wr(cmdVa, static_cast<uint32_t>(order.action), 4);
  s.wr(cmdVa + kCmdRecordPtrOffset, recordVa, 8);
  s.wr(cmdVa + kCmdKindOffset, static_cast<uint32_t>(order.kind), 4);
  for (std::size_t i = 0; i < kKickOrderRecordBytes; ++i) s.wr(recordVa + i, order.record[i], 1);
  s.wr(entry + kKickArg5Offset, 0, 1);
  s.wr(entry + kKickArg6Offset, LoadU32(MatchInfo(), kMiFrameOffset), 4);
  s.wr(entry + kKickArg7Offset, LoadU32(order.record.data(), kOrderPowerOffset), 4);
  s.wr(entry + kKickArg8Offset, arg8Va, 8);
  s.wr(arg8Va, 0, 4);
  s.gpr[4] = entry;
  s.gpr[1] = requestVa;
  s.gpr[2] = PVa(slot);
  s.gpr[8] = cmdVa;
  s.gpr[9] = 0;
  s.mem.wlog = ext.writeLog;
  ::pes_fn_140833CD0(s);
  ReturnSegments(s, ext, lent);
  PesKickRequest out;
  for (std::size_t i = 0; i < kKickRequestBytes; ++i) out.bytes[i] = static_cast<uint8_t>(s.mem.rd(requestVa + i, 1));
  return out;
}

PesKickDescriptor PesWorld::RunKickChooser(int slot, const PesKickRequest& request, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);

  // The Kick start's frame (FUN_140724CC0): the return address slot, the request (r8), the descriptor out (rcx). The descriptor
  // starts as zeros: the chooser stores every field it answers (FUN_140821170's copy).
  const uint64_t entry = kStackVa + kStackBytes - kKickFrameBytes;
  const uint64_t requestVa = entry + kKickRequestFrameOffset, descriptorVa = entry + kKickDescriptorFrameOffset;
  s.wr(entry, 0, 8);
  for (std::size_t i = 0; i < kKickRequestBytes; ++i) s.wr(requestVa + i, request.bytes[i], 1);
  s.wr(requestVa + kKickRequestActorOffset, PVa(slot), 8);  // the request names the kicker's P, whatever the caller's bytes held
  for (std::size_t i = 0; i < kKickDescriptorBytes; ++i) s.wr(descriptorVa + i, 0, 1);
  s.gpr[4] = entry;
  s.gpr[1] = descriptorVa;  // rcx: the descriptor out
  s.gpr[2] = PVa(slot);     // rdx: P, the kicker's actor object (ap)
  s.gpr[8] = requestVa;     // r8: the request
  s.mem.wlog = ext.writeLog;
  ::pes_fn_1408364D0(s);
  ReturnSegments(s, ext, lent);
  PesKickDescriptor out;
  for (std::size_t i = 0; i < kKickDescriptorBytes; ++i) out.bytes[i] = static_cast<uint8_t>(s.mem.rd(descriptorVa + i, 1));
  return out;
}

void PesWorld::BindAnimeChain(int slot, uint64_t engineP) {
  // The engine player's own chain (its +0xA08, the BodyAnimControl its phases run on). P+0xA04 says the anime player is built.
  PesState s = MemoryCall();
  StoreU64(P(slot), kPScalePtrOffset, s.rd(engineP + kPScalePtrOffset, 8));
  P(slot)[kPAnimeReadyOffset] = 1;
}

void PesWorld::WriteAnimeG(int slot, float g) {
  PesState s = MemoryCall();
  const uint64_t b = s.rd(LoadU64(P(slot), kPScalePtrOffset) + kPhysiqueNextOffset, 8);  // A+0xF0 -> B
  s.wr(b + kPhysiqueGOffset, PesState::bits(g), 4);                                       // B+0xC0 = G
}

void PesWorld::WriteAnimeRootPoint(int slot, const uint8_t* position12) {
  PesState s = MemoryCall();
  const uint64_t o2 = s.rd(LoadU64(P(slot), kPScalePtrOffset) + kAChildO2Offset, 8);  // A+0x188: the placement object
  for (std::size_t k = 0; k < 3; ++k) {
    uint32_t bits;
    std::memcpy(&bits, position12 + 4 * k, sizeof bits);
    s.wr(o2 + kO2PointOffset + 4 * k, bits, 4);
  }
  s.wr(o2 + kO2PointOffset + 12, PesState::bits(1.0f), 4);
}

void PesWorld::RunAnimeJoints(int slot, PesTrapExternals& ext) {
  // The placement object of the engine's chain (A+0x188, O2): the world matrix FUN_141EB49B0 turns the model-space joints with: the
  // heading's rotation about y in rows +0xA0 / +0xC0 (row-vector convention: x' = x cos + z sin), +0xB0 the up axis, the position row
  // +0xD0 (the root point), and the joint count at +0xF8. CONFIRMED against live matrices (heading P+0x20 = 94.66: row0 (-0.0812, 0,
  // -0.9967), row2 (0.9967, 0, -0.0812)).
  PesState s = MemoryCall();
  const uint64_t o2 = s.rd(LoadU64(P(slot), kPScalePtrOffset) + kAChildO2Offset, 8);
  const float heading = LoadF32(P(slot), kPHeadingOffset) * kDegToRad, c = std::cos(heading), sn = std::sin(heading);
  const float rows[3][3] = {{c, 0.0f, -sn}, {0.0f, 1.0f, 0.0f}, {sn, 0.0f, c}};
  for (std::size_t r = 0; r < 3; ++r)
    for (std::size_t k = 0; k < 3; ++k)
      s.wr(o2 + kPlacementRowOffset + r * kPlacementRowStride + 4 * k, PesState::bits(rows[r][k]), 4);
  s.wr(o2 + kPlacementJointCountOffset, kAnimeJointCount, 4);
  // The joint writer reads the pose the chain's phases left in the chain's own arrays (L1+0x50, A+0x20): no copy.
  RunOnP(slot, ::pes_fn_141EB49B0, ext);
}

void PesWorld::RunPlayerUpdate(int slot, PesTrapExternals& ext) {
  // The player update (FUN_1406F6CE0, the P vtable's update): the joint block P+0xB1C / P+0xB38..0xBA0 from FUN_141EB51A0, and the
  // per-tick flags.
  RunOnP(slot, ::pes_fn_1406F6CE0, ext);
}

bool PesWorld::JointPosition(int slot, int joint, PesTrapExternals& ext, float out[3]) {
  if (P(slot)[kPAnimeReadyOffset] == 0) return false;
  PesState st = MemoryCall();
  const std::size_t lent = LendExternals(st, ext);
  const uint64_t entry = MemoryFrame(kJointFrameBytes);
  st.wr(entry, 0, 8);
  st.gpr[4] = entry;
  st.gpr[1] = PVa(slot);                      // rcx: P
  st.gpr[2] = kScratchVa;                     // rdx: the answer record (three floats); the reader returns it
  st.gpr[8] = static_cast<uint64_t>(joint);   // r8: the joint index
  st.mem.wlog = ext.writeLog;
  ::pes_fn_141EB51A0(st);
  for (int k = 0; k < 3; ++k) {
    const uint32_t bits = static_cast<uint32_t>(st.rd(kScratchVa + 4 * static_cast<uint64_t>(k), 4));
    std::memcpy(&out[k], &bits, sizeof bits);
  }
  ReturnSegments(st, ext, lent);
  return true;
}

uint64_t PesWorld::CallPesFn(void (*fn)(PesState&), uint64_t rcx, uint64_t rdx, uint64_t r8, float xmm2, PesTrapExternals& ext) {
  PesState st = NewCall(Bytes());
  const std::size_t lent = LendExternals(st, ext);
  const uint64_t entry = kStackVa + kStackBytes - kJointFrameBytes;
  st.wr(entry, 0, 8);
  st.gpr[4] = entry;
  st.gpr[1] = rcx;
  st.gpr[2] = rdx;
  st.gpr[8] = r8;
  st.set_x_f32(2, xmm2);
  st.mem.wlog = ext.writeLog;
  fn(st);
  const uint64_t result = st.gpr[0];
  ReturnSegments(st, ext, lent);
  return result;
}

// Blocks of FUN_140792E10's A branch reached with no object at P+0x3AC8 (PES's DemoInfoRef, built by FUN_1406EB250, which GF does not
// run yet): counted, and their calls are not run (PesWorld::PushGateOpen).
static std::size_t gBookkeepingSkips = 0;

std::size_t PesWorld::BookkeepingSkips() { return gBookkeepingSkips; }

void PesWorld::BuildDemoInfoRef(int slot) {
  uint64_t object = 0;
  std::memcpy(&object, P(slot) + kPBookkeepingObjectOffset, sizeof object);
  if (object != 0) return;
  if (memory_ == nullptr) throw std::runtime_error("PesWorld::BuildDemoInfoRef: the world is not bound to the match's PES memory");
  memory_->Call(::pes_fn_1406EB250, {PVa(slot)});  // rcx: P
}

bool PesWorld::RunBookkeeping(int slot) {
  constexpr uint32_t kBookkeepingFlag = 0x80;  // P+0x2460 |= 0x80 in the block
  uint8_t* record = P(slot);
  uint32_t flags = 0;
  std::memcpy(&flags, record + kPBookkeepingFlagsOffset, sizeof flags);
  flags |= kBookkeepingFlag;
  std::memcpy(record + kPBookkeepingFlagsOffset, &flags, sizeof flags);
  uint64_t object = 0;
  std::memcpy(&object, record + kPBookkeepingObjectOffset, sizeof object);
  if (object == 0) {
    ++gBookkeepingSkips;
    std::fprintf(stderr, "PesWorld: the bookkeeping block was reached with no DemoInfoRef at P+0x3AC8 (slot %d)\n", slot);
    return false;
  }
  if (memory_ == nullptr) throw std::runtime_error("PesWorld::RunBookkeeping: the world is not bound to the match's PES memory");
  // The DemoInfoRef's calls run on the match's PES memory (its heap and registry), like the writer.
  const uint64_t info = memory_->Call(::pes_fn_1404511E0, {object});
  if (memory_->Call(::pes_fn_140A605E0, {info}) & 0xFF) memory_->Call(::pes_fn_140A607D0, {info, 0});  // the setter takes dl = 0
  memory_->Call(::pes_fn_140445750, {object});
  return true;
}

bool PesWorld::PushGateOpen(int slot, PesTrapExternals& ext) {
  constexpr uint8_t kTakingState = 1;          // *pcVar9 == 1: the taking path
  constexpr uint64_t kOneVa = 0x14256AE1C;     // DAT_14256AE1C (1.0): the scale both tests pass
  uint8_t* record = P(slot);
  if (record[kPTakingStateOffset] != kTakingState) return false;
  uint16_t action = 0;
  std::memcpy(&action, record + kPActionIdOffset, sizeof action);
  float one = 0.0f;
  std::memcpy(&one, ext.image + (kOneVa - ext.imageBase), sizeof one);
  const auto asInt = [](uint64_t value) { return static_cast<int32_t>(static_cast<uint32_t>(value)); };
  const uint64_t self = PVa(slot);
  const uint64_t table = CallPesFn(::pes_fn_1406B0ED0, 0, 0, 0, 0.0f, ext);
  const auto throwInEntry = [&]() { return asInt(CallPesFn(::pes_fn_1406E68C0, self, action, 0, 0.0f, ext)); };
  if (throwInEntry() >= asInt(CallPesFn(::pes_fn_1406AF620, table, action, 0, one, ext))) return false;  // test A
  const int32_t threshold = asInt(CallPesFn(::pes_fn_1406B08A0, table, action, 0, one, ext));
  float thirdArg = 0.0f;
  std::memcpy(&thirdArg, record + kPBookkeepingArgOffset, sizeof thirdArg);
  if (CallPesFn(::pes_fn_1406EC260, self, static_cast<uint32_t>(threshold), 0, thirdArg, ext) & 0xFF) RunBookkeeping(slot);
  return throwInEntry() < threshold;  // test B
}

void PesWorld::RunAnkleShove(int slot, float x, float y, float z, PesTrapExternals& ext) {
  PesState st = NewCall(Bytes());
  const std::size_t lent = LendExternals(st, ext);
  const uint64_t entry = kStackVa + kStackBytes - kJointFrameBytes;
  st.wr(entry, 0, 8);
  st.wr(entry + 0x28, 1, 1);  // the fifth argument, the flag 1 (the caller's [rsp+0x20], as FUN_140792E10 passes it)
  st.gpr[4] = entry;
  st.gpr[1] = PVa(slot);      // rcx: P
  st.set_x_f32(1, x);         // xmm1..xmm3: the root target, PES axes
  st.set_x_f32(2, y);
  st.set_x_f32(3, z);
  st.mem.wlog = ext.writeLog;
  ::pes_fn_141EB5BB0(st);
  ReturnSegments(st, ext, lent);
}

void PesWorld::RunOnP(int slot, void (*fn)(PesState&), PesTrapExternals& ext) {
  PesState st = MemoryCall();
  const std::size_t lent = LendExternals(st, ext);
  const uint64_t entry = MemoryFrame(kJointFrameBytes);
  st.wr(entry, 0, 8);
  st.gpr[4] = entry;
  st.gpr[1] = PVa(slot);  // rcx: P
  st.mem.wlog = ext.writeLog;
  fn(st);
  ReturnSegments(st, ext, lent);
}

PesKickStartResult PesWorld::RunKickStart(int slot, const PesKickOrder& order, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);

  // FUN_140724CC0's arguments: rcx the Kick object (the action table's pointer for the pass ids 8, 9 and 10: one object), rdx P, r8
  // the ball record (0x140725082 asks it for the predicted ball), r9 the info record whose +0xB8 is the cmd the builder takes and
  // whose +0x70 / +0x75 bytes feed its request (0 in every captured call), and the output record at [rsp + 0x28].
  // ponytail: the info record's cmd is GF's decision at the tick it selects the animation (the AI order writer FUN_14210E790 -> the
  // BP command is OPEN: docs/ports/pes-port-KickHeader.md section 4); the order's other bytes are PesKickOrder's named defaults.
  // Remove with that writer.
  const uint64_t entry = kStackVa + kStackBytes - kKickFrameBytes;
  const uint64_t infoVa = entry + kKickInfoFrameOffset, cmdVa = entry + kKickCmdFrameOffset, recordVa = entry + kKickRecordFrameOffset,
                 outVa = entry + kKickOutFrameOffset;
  s.wr(entry, 0, 8);
  for (std::size_t i = 0; i < kKickInfoCmdOffset; ++i) s.wr(infoVa + i, 0, 1);
  for (std::size_t i = 0; i < kKickOutBytes; ++i) s.wr(outVa + i, 0, 1);
  s.wr(cmdVa, static_cast<uint32_t>(order.action), 4);
  s.wr(cmdVa + kCmdRecordPtrOffset, recordVa, 8);
  s.wr(cmdVa + kCmdKindOffset, static_cast<uint32_t>(order.kind), 4);
  for (std::size_t i = 0; i < kKickOrderRecordBytes; ++i) s.wr(recordVa + i, order.record[i], 1);
  s.wr(entry + kKickArg5Offset, outVa, 8);
  s.gpr[4] = entry;
  s.gpr[1] = LoadU64(P(slot), kPActionTableOffset + kActionTablePointersOffset + sizeof(uint64_t) * kKickPassActionId);
  s.gpr[2] = PVa(slot);
  s.gpr[8] = BallVa();
  s.gpr[9] = infoVa;
  s.mem.wlog = ext.writeLog;
  ::pes_fn_140724CC0(s);
  ReturnSegments(s, ext, lent);
  PesKickStartResult r;
  r.started = (s.gpr[0] & 0xFF) != 0;
  if (r.started) {
    const uint8_t* p = P(slot);
    r.kind = static_cast<int>(LoadU32(p, kPKickKindOffset) & 0xFFFF);
    r.band = p[kPKickBandOffset];
    r.bucket = p[kPKickBucketOffset];
    r.side = p[kPKickSideOffset];
    r.motion = static_cast<int>(s.mem.rd(outVa + kKickOutMotionOffset, 4));
  }
  return r;
}

std::array<float, 4> PesWorld::RunRootMotion(int slot, uint32_t motion, float seconds, PesTrapExternals& ext) {
  PesState s = MemoryCall();
  const std::size_t lent = LendExternals(s, ext);

  // The geometry test's call (0x14082B02F): rcx = B, rdx = 0 (no second output), r8 = the output vector, xmm3 = the time in seconds
  // (frames / FUN_141E532D0's rate), the motion at [rsp + 0x20] and the sixth argument, a float, at [rsp + 0x28] of the caller: 0.
  const uint64_t entry = MemoryFrame(kRootMotionFrameBytes);
  const uint64_t outVa = entry + kRootMotionOutOffset;
  s.wr(entry, 0, 8);
  s.wr(entry + kRootMotionArg5Offset, motion, 4);
  s.wrf(entry + kRootMotionArg6Offset, 0.0f);
  s.gpr[4] = entry;
  s.gpr[1] = s.rd(LoadU64(P(slot), kPScalePtrOffset) + kPhysiqueNextOffset, 8);  // rcx: the engine chain's B (A+0xF0)
  s.gpr[2] = 0;
  s.gpr[8] = outVa;
  s.xmm[3][0] = PesState::bits(seconds);
  s.mem.wlog = ext.writeLog;
  ::pes_fn_141AFDF10(s);
  ReturnSegments(s, ext, lent);
  std::array<float, 4> out;
  for (std::size_t i = 0; i < out.size(); ++i) out[i] = s.mem.rdf(outVa + 4 * i);
  return out;
}

void PesWorld::RunBallNearest(int side, const std::array<bool, 22>& onPitch, PesTrapExternals& ext) {
  uint8_t* mi = MatchInfo();
  for (int slot = 0; slot < kBallListMen; ++slot) mi[kMiOnPitchOffset + slot] = onPitch[static_cast<std::size_t>(slot)] ? 1 : 0;
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kBallListFrameBytes;  // the return address slot; the writer takes no stack arguments
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = AiVa(side);  // rcx: the AI object
  s.mem.wlog = ext.writeLog;
  ::pes_fn_14045B090(s);
  ReturnSegments(s, ext, lent);
}

uint8_t PesWorld::RunAbilityByte(int slot, uint32_t id) {
  uint8_t* p = P(slot);
  p[kPByte2458Offset] = static_cast<uint8_t>(slot);
  StoreU64(p, kPInterfaceVtable0Offset, kPInterfaceVtableVa);
  PesState s = NewCall(Bytes());
  AttachImageTables(s);
  s.gpr[1] = PVa(slot);  // rcx: P
  s.gpr[2] = id;         // edx: the ability id
  ::pes_fn_1406E6660(s);
  return static_cast<uint8_t>(s.gpr[0]);
}

bool PesWorld::RunEntryAim(int slot, int side, uint32_t playState) {
  uint8_t* p = P(slot);
  p[kPByte2458Offset] = static_cast<uint8_t>(slot);
  StoreU64(p, kPInterfaceVtable0Offset, kPInterfaceVtableVa);
  StoreU64(p, kPPtr3AC0Offset, CtxVa(side));
  PeriodRecord& period = Period();
  const uint32_t saved = period.playState;
  period.playState = playState;
  PesState s = NewCall(Bytes());
  AttachImageTables(s);
  s.gpr[1] = PVa(slot);  // rcx: P
  ::pes_fn_1406BA7D0(s);
  period.playState = saved;
  return (s.gpr[0] & 0xFF) != 0;
}

bool PesWorld::RunTrapAdmit(int slot, uint32_t action, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;  // rsp at the entry: the return address slot
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = PVa(slot);  // rcx: P
  s.gpr[2] = action;     // edx: the action FUN_1406D9010 names in P's table
  s.mem.wlog = ext.writeLog;
  ::pes_fn_1406B4C10(s);
  ReturnSegments(s, ext, lent);
  return (s.gpr[0] & 0xFF) != 0;  // al
}

PesTickResult PesWorld::RunTrapTick(int slot, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  // The caller (0x1406E5FC0) hands the tick the action (rcx), P (rdx) and a pointer to a slot that holds its frame F (r8); F's
  // +0x870 is the ball record (the phase handlers read the ball's flags through it).
  const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;
  uint8_t* frame = TickFrame();
  StoreU64(frame, kFrameBallOffset, BallVa());
  StoreU64(frame, kFrameXPtrOffset, TickFrameXVa());
  s.wr(entry, 0, 8);
  s.wr(entry + kTickEntryFrameSlotOffset, TickFrameVa(), 8);
  s.gpr[4] = entry;
  s.gpr[1] = PVa(slot) + kPActionOffset;
  s.gpr[2] = PVa(slot);
  s.gpr[8] = entry + kTickEntryFrameSlotOffset;
  if (!heap_) heap_.reset(new PesHeap());
  heap_->Attach(s);  // the end handler's act4 start can run the series SetMotion, whose vector grows through the allocator
  std::vector<std::pair<uint64_t, uint8_t>> log;
  s.mem.wlog = &log;
  ::pes_fn_140797CD0(s);
  ReturnSegments(s, ext, lent);
  const uint8_t* p = P(slot);
  PesTickResult result;
  result.action = p[kPByteAC8Offset];
  for (const auto& [addr, value] : log)
    if (addr == PVa(slot) + kPMotionIssuedOffset) result.issue = value;
  if (ext.writeLog != nullptr) ext.writeLog->insert(ext.writeLog->end(), log.begin(), log.end());
  std::memcpy(&result.motion, p + kPWordAE0Offset, sizeof result.motion);
  result.mirror = p[kPMirrorOffset];
  result.segment = p[kPSegmentOffset];
  result.phase = p[kPPhaseOffset];
  result.playback = LoadF32(p, kPPlaybackOffset);
  result.startTime = LoadF32(p, kPStartTimeOffset);
  result.blend = LoadF32(p, kPBlendOffset);
  result.kind = p[kPKindOffset];
  return result;
}
// One PES frame of the Dribble action tick 0x1407B37D0 on `slot`'s P: the action object is the table's id-4 entry (P+0xC40 +
// +0x1528 + 4*8, the object with vtable 0x1425E2440), P, and the same caller frame F the trap tick takes (F+0x870 names the
// ball record). A path no proof reached aborts in the translated dispatch, loudly. Returns P+0xAC8 after the tick so the
// caller sees the dribble's own switch-outs (kick, tackle, re-trap).
PesWorld::DribbleTickResult PesWorld::RunDribbleTick(int slot, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;
  uint8_t* frame = TickFrame();
  // A frame RunDecisionFrame built already names its own X and the ball (the constructor FUN_140A851F0 wrote them).
  if (frameBuiltFor_ != slot) {
    StoreU64(frame, kFrameBallOffset, BallVa());
    StoreU64(frame, kFrameXPtrOffset, TickFrameXVa());
  }
  frameBuiltFor_ = -1;
  s.wr(entry, 0, 8);
  s.wr(entry + kTickEntryFrameSlotOffset, TickFrameVa(), 8);
  s.gpr[4] = entry;
  // The action object is the table's id-4 entry (built for every slot by ConstructActionTable, the object with vtable
  // 0x1425E2440). A zero entry is a structural defect, not a state: abort loudly rather than tick with no action.
  uint64_t action = 0;
  std::memcpy(&action, P(slot) + kPActionTableOffset + kActionTablePointersOffset +
                              kAnimeActionDribble * sizeof(uint64_t),
              sizeof action);
  if (action == 0) pes_dispatch_missing(0x1407B37D0);
  s.gpr[1] = action;
  s.gpr[2] = PVa(slot);
  s.gpr[8] = entry + kTickEntryFrameSlotOffset;
  if (!heap_) heap_.reset(new PesHeap());
  heap_->Attach(s);  // the stand/idle handlers' series SetMotion grows P's series vector through the allocator
  std::vector<std::pair<uint64_t, uint8_t>> log;
  s.mem.wlog = &log;
  ::pes_fn_1407B37D0(s);
  ReturnSegments(s, ext, lent);
  DribbleTickResult result;
  result.action = P(slot)[kPByteAC8Offset];
  const uint64_t issueCell = PVa(slot) + kPMotionIssuedOffset;
  for (const auto& [addr, value] : log)
    if (addr == issueCell) result.issue = value;
  if (ext.writeLog != nullptr) ext.writeLog->insert(ext.writeLog->end(), log.begin(), log.end());
  return result;
}

uint8_t* PesWorld::HeapHost(uint64_t va, uint64_t bytes) {
  return heap_ ? const_cast<uint8_t*>(heap_->Host(va, bytes)) : nullptr;
}

uint64_t PesWorld::HeapAlloc(uint64_t bytes, uint64_t align) {
  if (!heap_) heap_.reset(new PesHeap());
  return heap_->Alloc(bytes, align);
}

std::optional<PesWorld::SeriesFirst> PesWorld::SeriesFirstOf(int slot) const {
  const uint8_t* p = const_cast<PesWorld*>(this)->P(slot);
  uint32_t count;
  uint64_t data;
  std::memcpy(&count, p + kPSeriesCountOffset, sizeof count);
  std::memcpy(&data, p + kPSeriesDataOffset, sizeof data);
  if (count == 0 || !heap_) return std::nullopt;
  const uint8_t* entry = heap_->Host(data, kSeriesEntryBytes);
  if (entry == nullptr) return std::nullopt;
  uint32_t motion;
  std::memcpy(&motion, entry + kSeriesMotionOffset, sizeof motion);
  return SeriesFirst{static_cast<uint16_t>(motion), entry[kSeriesMirrorOffset] != 0};
}

// The ball executor's locals, at the top of the window's stack above the entry rsp: the aggregator's context, its vector and spin answers,
// the candidate builder's result struct and its previous-state input, a copy of the touch record, and the object the context's +0x28 names.
static constexpr std::size_t kBallFrameBytes = 0x900, kBallLocalsFromTop = 0x800;
static constexpr std::size_t kBallCtxOffset = 0, kBallVecOffset = 0x40, kBallSpinOffset = 0x50, kBallResultOffset = 0x80,
                             kBallPrevOffset = 0x1A0, kBallRecOffset = 0x240, kBallEntityOffset = 0x440;
static constexpr std::size_t kBallResultBytes = 0x110, kBallPrevBytes = 0x90, kBallEntityBytes = 0x100;
static constexpr uint64_t kFrameRateVa = 0x14351AE54ULL;  // FUN_141E532D0 returns this float
static constexpr std::size_t kRecTypeOffset = 0, kBallResultVelocityOffset = 0xC, kBallResultSpinOffset = 0x18;
static constexpr uint32_t kRecTypeVerticalClamp = 7, kRecTypeNoKick = 8;  // 0x1404253xx: the executor's special record types
static constexpr std::size_t kArg5Offset = 0x28, kArg6Offset = 0x30, kArg7Offset = 0x38;

// FUN_1409F1F20 (rcx F, rdx S, r8 T = S+0x50, stack: Q, the param_6 vector, the param_7 byte): PES's frame builder, proven on 14 REAL calls.
// FUN_1409F20C0 (its caller) copies the frame's outputs back into the AI object after the build; those copies are Q's retained fields and
// T's outputs, which the next build reads (kRetained*, kDecisionTOut*).
void PesWorld::EnsureDecisionBlocks(int slot) {
  if (!heap_) heap_.reset(new PesHeap());
  DecisionBlocks& b = decision_[slot];
  if (b.s == 0) {
    // S and T are one block (T = S + 0x50): the builder reaches T by S's address in PES's controller layout.
    b.s = HeapAlloc(kDecisionSBytes + kDecisionTBytes, 16);
    b.t = b.s + kDecisionSBytes;
    b.x = HeapAlloc(kPlanBytes, 16);
    b.vec = HeapAlloc(0x20, 16);
    uint8_t* t0 = HeapHost(b.t, kDecisionTBytes);
    for (std::size_t k = 0; k < sizeof kDecisionScratch / sizeof kDecisionScratch[0]; ++k) StoreU32(t0, kDecisionTScratchOffset + 4 * k, kDecisionScratch[k]);
    StoreF32(t0, kDecisionTUnsetAOffset, kDecisionUnset);
    StoreF32(t0, kDecisionTUnsetBOffset, kDecisionUnset);
  }
}

uint8_t* PesWorld::DecisionPlan(int slot) {
  EnsureDecisionBlocks(slot);
  return HeapHost(decision_[slot].x, kPlanBytes);
}

uint8_t* PesWorld::DecisionTeam(int slot) {
  EnsureDecisionBlocks(slot);
  return HeapHost(decision_[slot].t, kDecisionTBytes);
}

void PesWorld::FillPlan(int slot, const AiFrameDecision& d) {
  uint8_t* q = DecisionPlan(slot);
  // The plan: one row naming the speed, aimed at one point. PES's plans carry a leading row (gait 1, 16 km/h, flag 1) before the row in
  // force, as every captured plan does.
  std::memset(q, 0, kPlanRowsOffset);
  if (d.active) {
    q[kPlanIndexOffset] = 1;
    q[kPlanPointCountOffset] = 2;
    std::memcpy(q + kPlanPointsOffset, d.target, sizeof d.target);
    std::memcpy(q + (1 + kPlanPathBias) * kPlanPointBytes, d.target, sizeof d.target);  // index 1: the point FUN_140A75720 names
    q[kPlanRowOffset] = 1;
    q[kPlanRowCountOffset] = 2;
    uint8_t* row0 = q + kPlanRowsOffset;
    StoreF32(row0, kPlanRowSpeedOffset, kPlanLeadRowSpeedKmh);
    StoreU32(row0, kPlanRowGaitOffset, kPlanLeadRowGait);
    row0[kPlanRowFlagOffset] = 1;
    uint8_t* row1 = row0 + kPlanRowBytes;
    StoreF32(row1, kPlanRowSpeedOffset, d.speedKmh);
    StoreU32(row1, kPlanRowGaitOffset, d.gaitRow);
    row1[kPlanRowFlagOffset] = 0;
  }
}

void PesWorld::FillTemplate(int slot, const AiFrameDecision& d, PesTrapExternals& ext) {
  EnsureDecisionBlocks(slot);
  DecisionBlocks& b = decision_[slot];
  uint8_t* t = HeapHost(b.t, kDecisionTBytes);
  uint8_t* tpl = t + kDecisionTScratchOffset;
  // FUN_140928FC0: the constructor's defaults, with F+0x868 / F+0x86C (the frame's X pointer) cleared, copied into the template every frame.
  {
    PesState s = NewCall(Bytes());
    const std::size_t lent = LendExternals(s, ext);
    heap_->Attach(s);
    const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;
    s.wr(entry, 0, 8);
    s.gpr[4] = entry;
    s.gpr[1] = b.t + kDecisionTScratchOffset;
    ::pes_fn_140A85270(s);
    s.wr(entry, 0, 8);
    s.gpr[4] = entry;
    s.gpr[1] = b.t + kDecisionTScratchOffset;
    ::pes_fn_140A85820(s);
    ReturnSegments(s, ext, lent);
  }
  StoreU64(tpl, 0x868, 0);
  if (!d.active) return;
  const uint8_t* man = ManRecord(slot);
  float px, pz;
  std::memcpy(&px, man + kManPosXOffset, 4);
  std::memcpy(&pz, man + kManPosXOffset + 8, 4);
  const float dx = d.target[0] - px, dz = d.target[2] - pz;
  const float dist = std::sqrt(dx * dx + dz * dz);
  const float dirX = dx / dist, dirZ = dz / dist;
  uint32_t speedClass = 0;
  for (std::size_t k = 0; k < 4; ++k)
    if (d.speedKmh >= kSpeedClassBandsKmh[k]) speedClass = static_cast<uint32_t>(k + 1);
  StoreU32(tpl, kTplKind, d.kind);
  StoreU32(tpl, kTplMode, d.mode);
  StoreU32(tpl, kTplFrame, d.frameStamp);
  for (const std::size_t off : {kTplTarget2X, kTplTarget3X, kTplTarget4X, kTplTarget5X}) StoreF32(tpl, off, d.target[0]);
  for (const std::size_t off : {kTplTarget2Z, kTplTarget3Z, kTplTarget4Z, kTplTarget5Z}) StoreF32(tpl, off, d.target[2]);
  // The point F+0x14.. is the ball's sample 0 (B+0x88: x, height, z): on all 8 open-play captures it equals the ball record's first sample
  // (the AI's look point; the move target within 0.2 m of the root steers by it too, MoveHostAdapter's atRoot).
  const uint8_t* ball = image_->ball.bytes.data() + kBallSamplesOffset;
  StoreF32(tpl, kTplTargetX, LoadF32(ball, kBallSampleXOffset));
  StoreF32(tpl, kTplTargetY, LoadF32(ball, kBallSampleYOffset));
  StoreF32(tpl, kTplTargetZ, LoadF32(ball, kBallSampleZOffset));
  for (const std::size_t off : {kTplPosX, kTplPos2X}) StoreF32(tpl, off, px);
  for (const std::size_t off : {kTplPosZ, kTplPos2Z}) StoreF32(tpl, off, pz);
  for (const std::size_t off : {kTplDist, kTplDist2}) StoreF32(tpl, off, dist);
  for (const std::size_t off : {kTplDirX, kTplDir2X}) StoreF32(tpl, off, dirX);
  for (const std::size_t off : {kTplDirZ, kTplDir2Z}) StoreF32(tpl, off, dirZ);
  StoreU32(tpl, kTplSituation, d.situation);
  StoreU32(tpl, kTplClass, speedClass);
  StoreU32(tpl, kTplPointCount, d.pathPoints);
}

void PesWorld::RunFrameBuilder(int slot, PesTrapExternals& ext, uint8_t aiFlag) {
  EnsureDecisionBlocks(slot);
  DecisionBlocks& b = decision_[slot];
  uint8_t* sBlock = HeapHost(b.s, kDecisionSBytes + kDecisionTBytes);
  uint8_t* q = HeapHost(b.x, kPlanBytes);
  uint8_t* t = sBlock + kDecisionSBytes;
  StoreU32(sBlock, kDecisionSSlotOffset, static_cast<uint32_t>(slot));
  StoreU64(sBlock, kDecisionSPOffset, PVa(slot));
  const uint8_t* man = ManRecord(slot);
  std::memcpy(q + kPlanFacingOffset, man + kManFacingOffset, 4);
  std::memcpy(q + kPlanPosOffset, man + kManPosXOffset, 12);
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kTrapFrameBytes;
  heap_->Attach(s);
  s.mem.wlog = ext.writeLog;
  s.wr(entry, 0, 8);
  s.wr(entry + kArg5Offset, b.x, 8);
  s.wr(entry + kArg6Offset, b.vec, 8);
  s.wr(entry + kArg7Offset, aiFlag, 1);
  s.gpr[4] = entry;
  s.gpr[1] = TickFrameVa();
  s.gpr[2] = b.s;
  s.gpr[8] = b.t;
  s.gpr[9] = 0;
  ::pes_fn_1409F1F20(s);
  // FUN_1409F20C0's copy-back of the frame: the mode, the weight, the target and the second point, F+0x54 / F+0x58, the heading delta
  // (the bearing from the man to F+0x20, or his facing when he stands on it), and T's class and weight.
  const uint8_t* f = TickFrame();
  StoreU32(q, kRetainedMode, LoadU32(f, 4));
  StoreU32(q, kRetainedWeight, LoadU32(f, 0x5E4));
  std::memcpy(q + kRetainedTarget, f + 0x14, 12);
  std::memcpy(q + kRetainedSecond, f + 0x2C, 12);
  StoreU32(q, kRetainedF54, LoadU32(f, 0x54));
  StoreU32(q, kRetainedF58, LoadU32(f, 0x58));
  if (std::memcmp(q + kPlanPosOffset, f + 0x20, 12) == 0) {
    std::memcpy(q + kRetainedHeading, q + kPlanFacingOffset, 4);
  } else {
    s.gpr[4] = entry;
    s.wr(entry, 0, 8);
    s.gpr[1] = b.vec + 0x10;
    s.gpr[2] = b.x + kPlanPosOffset;
    s.gpr[8] = TickFrameVa() + 0x20;
    ::pes_fn_140439E50(s);
    const uint32_t bearing = static_cast<uint32_t>(s.mem.rd(s.gpr[0], 4));
    StoreU32(q, kRetainedHeading, bearing);
  }
  t[kDecisionTOutClassOffset] = f[0x5C];
  // INF: T+0x5C holds the class F+0x5C of the build before (it equals the call's own F+0x5C on all 14 captures); no writer is known.
  StoreU32(t, kDecisionTSpeedClassOffset, f[0x5C]);
  StoreU32(t, kDecisionTOutWeightOffset, LoadU32(f, 0x5E4));
  ReturnSegments(s, ext, lent);
  frameBuiltFor_ = slot;
}

void PesWorld::RunDecisionFrame(int slot, const AiFrameDecision& d, PesTrapExternals& ext) {
  FillPlan(slot, d);
  FillTemplate(slot, d, ext);
  RunFrameBuilder(slot, ext, d.aiFlag);
}


PesWorld::BallTouchResult PesWorld::RunBallTouch(int slot, const PesBodyScanOut& rec, PesTrapExternals& ext) {
  const uint32_t type = LoadU32(rec.bytes.data(), kRecTypeOffset);
  if (type == kRecTypeVerticalClamp || type == kRecTypeNoKick) pes_dispatch_missing(0x140425010);
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kBallFrameBytes;
  const uint64_t locals = kStackVa + kStackBytes - kBallLocalsFromTop;
  const uint64_t recVa = locals + kBallRecOffset, ctx = locals + kBallCtxOffset, vec = locals + kBallVecOffset,
                 spin = locals + kBallSpinOffset, result = locals + kBallResultOffset, prev = locals + kBallPrevOffset;
  for (std::size_t i = 0; i < kScanOutBytes; i += sizeof(uint64_t)) {
    uint64_t word;
    std::memcpy(&word, rec.bytes.data() + i, sizeof word);
    s.wr(recVa + i, word, sizeof word);
  }
  for (std::size_t i = 0; i < kBallEntityBytes; i += sizeof(uint64_t)) s.wr(locals + kBallEntityOffset + i, 0, sizeof(uint64_t));
  for (std::size_t i = 0; i < kBallPrevBytes; i += sizeof(uint64_t)) s.wr(prev + i, 0, sizeof(uint64_t));
  for (std::size_t i = 0; i < 0x20; i += sizeof(uint64_t)) { s.wr(vec + i, 0, sizeof(uint64_t)); s.wr(spin + i, 0, sizeof(uint64_t)); }
  s.mem.wlog = ext.writeLog;
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  // FUN_140A48A10(G, idx): the man's player-info record, the aggregator's first context word (0x140425288 .. 0x1404252B0).
  s.gpr[1] = kWorldWindowVa;
  s.gpr[2] = static_cast<uint64_t>(slot);
  ::pes_fn_140A48A10(s);
  const uint64_t info = s.gpr[0];
  // FUN_140865B80(ctx, entity+0x30, info, rec, idx): the context.
  s.gpr[4] = entry;
  s.wr(entry, 0, 8);
  s.wr(entry + kArg5Offset, static_cast<uint64_t>(slot), 4);
  s.gpr[1] = ctx;
  s.gpr[2] = locals + kBallEntityOffset;
  s.gpr[8] = info;
  s.gpr[9] = recVa;
  ::pes_fn_140865B80(s);
  // FUN_140865D70(ctx, &vec, &spin): the touch vector and spin.
  s.gpr[1] = ctx;
  s.gpr[2] = vec;
  s.gpr[8] = spin;
  ::pes_fn_140865D70(s);
  // The executor scales the vector by the frame rate (0x1404255xx: local_1c8 * FUN_141E532D0()), a single toucher needing no average.
  const float rate = s.rdf(kFrameRateVa);
  for (int k = 0; k < 3; ++k) {
    float v;
    uint32_t bits = static_cast<uint32_t>(s.rd(vec + 4 * k, 4));
    std::memcpy(&v, &bits, sizeof v);
    v *= rate;
    std::memcpy(&bits, &v, sizeof v);
    s.wr(vec + 4 * k, bits, 4);
  }
  // FUN_140874860(result, rec, ball record, prev, &vec, &spin, 1): the kick application's candidate.
  s.gpr[4] = entry;
  s.wr(entry, 0, 8);
  s.wr(entry + kArg5Offset, vec, 8);
  s.wr(entry + kArg6Offset, spin, 8);
  s.wr(entry + kArg7Offset, 1, 1);
  s.gpr[1] = result;
  s.gpr[2] = recVa;
  s.gpr[8] = BallVa();
  s.gpr[9] = prev;
  ::pes_fn_140874860(s);
  ReturnSegments(s, ext, lent);
  BallTouchResult out;
  for (int k = 0; k < 3; ++k) {
    const uint32_t v = static_cast<uint32_t>(s.mem.rd(result + kBallResultVelocityOffset + 4 * k, 4));
    const uint32_t w = static_cast<uint32_t>(s.mem.rd(result + kBallResultSpinOffset + 4 * k, 4));
    std::memcpy(&out.velocity[k], &v, sizeof v);
    std::memcpy(&out.spin[k], &w, sizeof w);
  }
  return out;
}

// The scan's call frame: the output record sits above the entry rsp in the window's stack, zeroed as the anime driver zeroes it before
// the scan; the callee frames grow below the entry.
static constexpr std::size_t kScanFrameBytes = 0x600, kScanOutAboveEntry = 0x200;
// Win64: the 5th integer-class argument sits above the return address and the 32-byte shadow space.
static constexpr uint64_t kArmFirstStackArg = 0x28;

PesBodyScanOut PesWorld::RunBodyScan(int slot, PesTrapExternals& ext) {
  PesState s = NewCall(Bytes());
  const std::size_t lent = LendExternals(s, ext);
  const uint64_t entry = kStackVa + kStackBytes - kScanFrameBytes;
  const uint64_t out = entry + kScanOutAboveEntry;
  s.wr(entry, 0, 8);
  for (std::size_t i = 0; i < kScanOutBytes; i += sizeof(uint64_t)) s.wr(out + i, 0, sizeof(uint64_t));
  s.gpr[4] = entry;
  s.gpr[1] = PVa(slot);  // rcx: P
  s.gpr[2] = out;        // rdx: the driver's output record
  s.mem.wlog = ext.writeLog;
  ::pes_fn_1406EDCE0(s);
  ReturnSegments(s, ext, lent);
  PesBodyScanOut result;
  for (std::size_t i = 0; i < kScanOutBytes; ++i) result.bytes[i] = static_cast<uint8_t>(s.mem.rd(out + i, 1));
  return result;
}

PesWorld::AdjusterFrame PesWorld::ReadAdjusterFrame(int slot) {
  // The tick's outputs in B (FUN_1406EEDF0 wrote them after the adjusters stepped): the strike valid byte B+0x81 and the root step B+0x90
  // (x, y, z), the yaw valid byte B+0x82 with the absolute yaw's direction (sin at B+0xA4, cos at B+0xAC), or in the flag (rate) mode the
  // valid byte B+0xB8 and the rate B+0xBC (radians this tick).
  PesState st = MemoryCall();
  const uint64_t a = LoadU64(P(slot), kPScalePtrOffset);
  const uint64_t b = st.rd(a + kPhysiqueNextOffset, 8);
  const uint64_t o2 = st.rd(a + kAChildO2Offset, 8);
  const auto f32 = [&st](uint64_t va) {
    const uint32_t bits = static_cast<uint32_t>(st.rd(va, 4));
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
  };
  AdjusterFrame frame;
  frame.strikeMoved = (st.rd(b + kBStrikeValidOffset, 1) & 0xFFu) != 0;
  if (frame.strikeMoved) {
    // The root point was the step's start (O2+0xD0): the displacement is the step minus it.
    frame.x = f32(b + kBStepOffset) - f32(o2 + kO2PointOffset);
    frame.z = f32(b + kBStepOffset + 8) - f32(o2 + kO2PointOffset + 8);
  }
  frame.yawIsRate = P(slot)[kPYawAdjusterOffset + kAdjYawFlagOffset] != 0;
  if (frame.yawIsRate) {
    frame.yawStepped = (st.rd(b + kBYawRateValidOffset, 1) & 0xFFu) != 0;
    frame.yawRad = f32(b + kBYawRateOffset);
  } else {
    frame.yawStepped = (st.rd(b + kBYawValidOffset, 1) & 0xFFu) != 0;
    // B+0xA4 and B+0xAC are the sine and cosine of HALF the absolute yaw (the handover's values: P+0x4F0 = 3.5822, sin(1.7911) = 0.97583).
    frame.yawRad = 2.0f * std::atan2(f32(b + kBYawSinOffset), f32(b + kBYawCosOffset));
  }
  return frame;
}

void PesWorld::RunAdjusters(int slot, float tickSeconds, PesTrapExternals& ext) {
  PesState st = MemoryCall();
  const std::size_t lent = LendExternals(st, ext);
  const uint64_t entry = MemoryFrame(kJointFrameBytes);
  st.wr(entry, 0, 8);
  st.gpr[4] = entry;
  st.gpr[1] = PVa(slot);         // rcx: P
  st.set_x_f32(1, tickSeconds);  // xmm1: the tick in seconds (PES's p2: one logic frame, 1/54 s)
  st.mem.wlog = ext.writeLog;
  ::pes_fn_141EB5E70(st);
  ReturnSegments(st, ext, lent);
}

void PesWorld::ArmYaw(int slot, float fromDeg, float toDeg, int ticks, bool overrideMode) {
  const uint64_t entry = kStackVa + kStackBytes - kScanFrameBytes;
  uint32_t bits;
  PesState s = NewCall(Bytes());
  AttachImageTables(s);
  s.wr(entry, 0, 8);
  s.gpr[4] = entry;
  s.gpr[1] = PVa(slot) + kPYawAdjusterOffset;  // rcx: the yaw adjuster
  s.gpr[2] = PVa(slot);                        // rdx: P (the interface object at P+0xAB8 is read from it)
  std::memcpy(&bits, &fromDeg, sizeof bits);
  s.xmm[1][0] = bits;
  std::memcpy(&bits, &toDeg, sizeof bits);
  s.xmm[2][0] = bits;
  s.gpr[9] = static_cast<uint32_t>(ticks);
  s.wr(entry + kArmFirstStackArg, overrideMode ? 1 : 0, 1);  // 5th argument: the override flag; the 6th and 7th are 0
  s.wr(entry + kArmFirstStackArg + 8, 0, 1);
  s.wr(entry + kArmFirstStackArg + 16, 0, 1);
  ::pes_fn_141EB35A0(s);
  PesState arm = NewCall(Bytes());
  AttachImageTables(arm);
  arm.wr(entry, 0, 8);
  arm.gpr[4] = entry;
  arm.gpr[1] = PVa(slot) + kPYawAdjusterOffset;
  ::pes_fn_141EB3AE0(arm);  // state 1 -> 2
}

void PesWorld::SetRootFacing(int slot, float angleDeg) {
  StoreF32(P(slot), kPHeadingOffset, angleDeg);
  ArmYaw(slot, angleDeg, angleDeg, 1, false);
}

void PesWorld::WriteJointBlock(int slot, const BoneFrames& frames, const std::array<bool, kScanBoneCount>& mask) {
  uint8_t* p = P(slot);
  constexpr std::size_t kPosBytes = 3 * sizeof(float), kRotBytes = 4 * sizeof(float);
  for (std::size_t bone = 0; bone < kScanBoneCount; ++bone) {
    if (!mask[bone]) continue;
    std::memcpy(p + kPJointPrevPosOffset + bone * kPosBytes, p + kPJointPosOffset + bone * kPosBytes, kPosBytes);
    std::memcpy(p + kPJointPrevRotOffset + bone * kRotBytes, p + kPJointRotOffset + bone * kRotBytes, kRotBytes);
    std::memcpy(p + kPJointPosOffset + bone * kPosBytes, frames[bone].position.data(), kPosBytes);
    std::memcpy(p + kPJointRotOffset + bone * kRotBytes, frames[bone].rotation.data(), kRotBytes);
  }
  p[kPJointReadyOffset] = 1;
}

void PesWorld::SetTickFrame(int slot, float bodyHeadingDeg) {
  uint8_t* frame = TickFrame();
  const TickPlan& plan = tickPlan_[slot];
  StoreF32(frame, kFrameHeadingOffset, plan.headingDeg);
  StoreU32(frame, kFrameKindOffset, static_cast<uint32_t>(plan.kind));
  StoreF32(frame, kFrameWeightOffset, plan.kind == kTickKindDirectional ? kTickWeightDirectional : kTickWeightControl);
  StoreF32(TickFrameX(), kFrameXHeadingOffset, bodyHeadingDeg);
}

uint8_t* PesWorld::AnimeRecord(int slot) { return InWindow(Bytes(), Answer(&::pes_fn_140A48910, Bytes(), slot)); }

uint8_t* PesWorld::ManRecord(int slot) { return BoundRecord(Bytes(), Answer(&::pes_fn_140A48A10, Bytes(), slot)); }

bool PesWorld::Involved(int official) {
  uint8_t* frame = Block(official) + kOfficialFrameOffset;
  StoreU32(frame, kOfficialFrameIndexOffset, static_cast<uint32_t>(official));
  PesState s = NewCall(Bytes());
  s.gpr[1] = VaOf(frame);  // rcx = A0, the official's per-frame record
  ::pes_fn_140A3A690(s);
  return (s.gpr[0] & 0xFF) != 0;  // al
}

void PesWorld::AttachImageTables(::PesState& s) const {
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.mem.Forget();
}

bool PesWorld::RunPassTarget(int side, uint32_t playState, std::vector<std::pair<uint64_t, uint8_t>>* writeLog) {
  uint8_t* brain = Brain(side);
  StoreU64(brain, kBrainTeamOffset, SideVa(side));  // the tick's bind (step 0): Y+0x6D50 = T, cleared at its end (step 48)
  PeriodRecord& period = Period();
  const uint32_t saved = period.playState;
  period.playState = playState;
  PesState s = NewCall(Bytes());
  AttachImageTables(s);  // the none record the event queries return on an empty ring (kind 0x37), and the 54 Hz cells
  s.mem.wlog = writeLog;
  s.gpr[1] = BrainVa(side);  // rcx: Y
  ::pes_fn_1404FB2A0(s);
  StoreU64(brain, kBrainTeamOffset, 0);
  period.playState = saved;
  image_->press.selector[side] = static_cast<uint8_t>(s.gpr[0] & 0xFF);
  return (s.gpr[0] & 0xFF) != 0;
}

void PesWorld::BindAi(int side) {
  uint8_t* ai = Ai(side);
  StoreU64(ai, kAiContextPtrOffset, AiVa(side) + kAiArrayOffset);
  StoreU64(ai, kAiMaPtrOffset, MaVa(side));
  uint8_t* array = ai + kAiArrayOffset;
  const auto entry = [array](std::size_t index, uint64_t va) { StoreU64(array, sizeof(uint64_t) * index, va); };
  entry(kAiArrayMatchInfo, MatchInfoVa());
  entry(kAiArraySetup, AiVa(side) + kAiSetupOffset);
  entry(kAiArrayPitch, PitchVa());
  entry(kAiArrayBall, BallVa());
  entry(kAiArrayRoster, RosterVa());
  entry(kAiArrayEvents, EventsVa());
  for (int slot = 0; slot < kSideCount * kSlotsPerSide; ++slot) {
    entry(kAiArrayMen + slot, ManVa(slot));
    entry(kAiArraySlots + slot, SlotVa(slot));
    entry(kAiArrayAnime + slot, AnimeVa(slot));
  }
  for (int team = 0; team < kSideCount; ++team) {
    entry(kAiArrayInfo + team, TeamInfoVa(team));
    entry(kAiArraySides + team, SideVa(team));
  }
  entry(kAiArrayChaser, AiVa(side) + kAiChaserOffset);
}

void PesWorld::RunArrivalList(int side, std::vector<std::pair<uint64_t, uint8_t>>* writeLog) {
  PesState s = NewCall(Bytes());
  AttachImageTables(s);  // the fps cells and the angle tables the list's time terms read
  s.mem.wlog = writeLog;
  s.gpr[1] = AiVa(side);  // rcx: the AI object
  ::pes_fn_14045E0D0(s);
}

void PesWorld::BindSanction() {
  PesSanctionImage& z = image_->sanction;
  for (int side = 0; side < kSideCount; ++side) {
    uint8_t* team = TeamInfoRecord(side);
    StoreU32(team, kSideIdOffset, static_cast<uint32_t>(side));
    // The side id and the slot-to-entry map: PES's team-info constructor (BuildTeamInfo, on a match) writes the same identity map at
    // construction; a world without install tables (the sanction tests) gets it here. ponytail: PES's map is later a permutation by
    // lineup (0x140A3AF90 reads it); its reorder writer is not decoded.
    for (int place = 0; place < kSlotsPerSide; ++place)
      StoreU32(team, kSideInfoIndexOffset + sizeof(uint32_t) * place, static_cast<uint32_t>(place));
  }
  const uint64_t block = SanctionVa(offsetof(PesSanctionImage, analyzeBlock));
  const uint64_t events = EventsVa();  // A1+0xE0 is the match's own store: the ball events the judge reads are the ones it wrote
  std::memcpy(z.analyze.data() + kAnalyzeBlockPtrOffset, &block, sizeof block);
  std::memcpy(z.analyze.data() + kAnalyzeEventsPtrOffset, &events, sizeof events);
  // The judge's ctx cell names A1, its +0x3C0 names JR: 0x1405B7470 reads the cell as **(judge+0x3B8).
  const uint64_t analyze = SanctionVa(offsetof(PesSanctionImage, analyze));
  std::memcpy(z.judgeCtx.data(), &analyze, sizeof analyze);
  const uint64_t ctx = SanctionVa(offsetof(PesSanctionImage, judgeCtx));
  const uint64_t result = SanctionVa(offsetof(PesSanctionImage, judgeResult));
  std::memcpy(z.judge.data() + kJudgeCtxPtrOffset, &ctx, sizeof ctx);
  std::memcpy(z.judge.data() + kJudgeResultPtrOffset, &result, sizeof result);
}

void PesWorld::SetFieldInfo(float halfLength_m, float halfWidth_m) {
  uint8_t* info = image_->pitch.bytes.data();
  StoreF32(info, kFieldInfoHalfLengthOffset, halfLength_m);
  StoreF32(info, kFieldInfoHalfWidthOffset, halfWidth_m);
}

void PesWorld::SetPlayerInfo(int slot, uint32_t id, int yellows) {
  uint8_t* record = TeamInfoRecord(slot / kSlotsPerSide) + kSidePlayerInfoOffset +
                    static_cast<std::size_t>(slot % kSlotsPerSide) * kSidePlayerInfoStride;
  record[kTeamInfoYellowsOffset] = static_cast<uint8_t>(yellows);
  StoreU32(record, kTeamInfoIdOffset, id);
}

void PesWorld::PushFoulEvent(const FoulEvent& event) {
  PesSanctionImage& z = image_->sanction;
  uint8_t* source = z.foulSource.data();
  std::memset(source, 0, kEventRecordBytes);
  StoreU32(source, kFoulEventKindOffset, kFoulEventKind);
  // The stamps at +4/+8 are not written: the tree does not read them and GF's judge has no played-frame word yet.
  StoreU32(source, kFoulEventPeriodOffset, event.periodState);
  StoreU32(source, kFoulEventFoulKindOffset, event.foulKind);
  StoreU32(source, kFoulEventCardOffset, event.cardLevel);
  StoreU32(source, kFoulEventSideOffset, event.side);
  source[kFoulEventInjuredOffset] = event.injured ? 1 : 0;
  PesState s = NewCall(Bytes());
  s.gpr[1] = EventsVa() + kEventFoulRing * kEventRingStride;
  s.gpr[2] = SanctionVa(offsetof(PesSanctionImage, foulSource));
  ::pes_fn_140A3DAC0(s);
}

uint32_t PesWorld::DecideSanction() {
  PesState s = NewCall(Bytes());
  s.gpr[1] = SanctionVa(offsetof(PesSanctionImage, request));  // rcx = A0
  s.gpr[2] = SanctionVa(offsetof(PesSanctionImage, analyze));  // rdx = A1
  ::pes_fn_14047F170(s);
  StoreU32(image_->sanction.request.data(), kRequestSceneOffset, static_cast<uint32_t>(s.gpr[0]));  // eax
  return static_cast<uint32_t>(s.gpr[0]);
}

PesWorld::JudgeVerdict PesWorld::DecideJudge(int victim, int fouler) {
  uint8_t* judge = image_->sanction.judge.data();
  judge[kJudgePendingOffset] = 0;
  PesState s = NewCall(Bytes());
  s.gpr[1] = SanctionVa(offsetof(PesSanctionImage, judge));  // rcx = the judge
  s.gpr[2] = static_cast<uint32_t>(victim);                  // edx = A
  s.gpr[8] = static_cast<uint32_t>(fouler);                  // r8d = B
  ::pes_fn_1405B7470(s);
  JudgeVerdict verdict;
  verdict.pending = judge[kJudgePendingOffset] != 0;
  if (!verdict.pending) return verdict;
  verdict.level = LoadU32(judge, kJudgeLevelOffset);
  verdict.points = judge[kJudgePointsOffset];
  verdict.restart = LoadU32(judge, kJudgeRestartOffset);
  verdict.type = judge[kJudgeTypeOffset];
  return verdict;
}

uint32_t PesWorld::CommitJudge() {
  PesState s = NewCall(Bytes());
  s.gpr[1] = SanctionVa(offsetof(PesSanctionImage, judge));                // rcx = the judge
  s.gpr[2] = SanctionVa(offsetof(PesSanctionImage, judge)) + kJudgePendingRecordOffset;  // rdx = the pending foul
  ::pes_fn_143F546F0(s);
  const uint8_t* result = JudgeResult();
  std::memcpy(MatchInfo() + kMiRestartKindOffset, result, kJudgeSyncBytes);
  return LoadU32(result, kJudgeResultCardLevelOffset);
}

void PesWorld::EndWhistle() {
  std::memset(image_->sanction.judgeResult.data(), 0, kJudgeSyncBytes);
  std::memset(MatchInfo() + kMiRestartKindOffset, 0, kJudgeSyncBytes);
}

PesWorld::JudgeVerdict PesWorld::DecideContact(const ContactFacts& facts) {
  constexpr std::size_t kStagedBytes = kAnimeTackleKindOffset + 4;
  uint8_t* animeA = Block(facts.victim);
  uint8_t* animeB = Block(facts.fouler);
  uint8_t savedA[kStagedBytes], savedB[kStagedBytes];
  std::memcpy(savedA, animeA, kStagedBytes);
  std::memcpy(savedB, animeB, kStagedBytes);
  std::memset(animeA, 0, kStagedBytes);
  std::memset(animeB, 0, kStagedBytes);
  const auto setFlag = [](uint8_t* anime, int bit) {
    uint64_t flags;
    std::memcpy(&flags, anime + kAnimeFlagsOffset, sizeof flags);
    flags |= uint64_t{1} << bit;
    std::memcpy(anime + kAnimeFlagsOffset, &flags, sizeof flags);
  };
  animeA[kAnimeActionOffset] = facts.victimFell ? kActionFall : facts.victimStaggered ? kActionStagger : 0;
  if (facts.victimFace) setFlag(animeA, kFlagFace);
  animeB[kAnimeActionOffset] = facts.foulerAction;
  // 0x140A63DA0: a challenge (0xB..0xE) has played the ball with flag 15 set, any other action with flag 16.
  if (facts.playedBall) {
    const bool challenge = facts.foulerAction >= kActionSlide && facts.foulerAction <= kActionBlock;
    setFlag(animeB, challenge ? kFlagPlayedBall : kFlagChallenge);
  }
  uint8_t* slotB = SlotRecord(facts.fouler);
  slotB[kSlotIntentOffset] = facts.intent ? 1 : 0;
  slotB[kSlotFairOffset] = 0;
  StoreF32(slotB, kSlotApproachAngleOffset, facts.targeted ? facts.approachAngle_deg : 0.0f);
  StoreU32(slotB, kSlotTargetValidOffset, facts.targeted ? 1u : 0u);
  StoreU32(slotB, kSlotTargetIdOffset, facts.targeted ? static_cast<uint32_t>(facts.victim) : 0xFFFFFFFFu);
  StoreU32(slotB, kSlotForceTargetOffset, facts.targeted ? static_cast<uint32_t>(facts.victim) : 0xFFFFFFFFu);
  StoreF32(slotB, kSlotTargetPointOffset, facts.targetX);
  StoreF32(slotB, kSlotTargetPointOffset + sizeof(float), facts.targetY);
  StoreF32(slotB, kSlotTargetPointOffset + 2 * sizeof(float), facts.targetZ);
  const JudgeVerdict verdict = DecideJudge(facts.victim, facts.fouler);
  std::memcpy(animeA, savedA, kStagedBytes);
  std::memcpy(animeB, savedB, kStagedBytes);
  return verdict;
}

void PesWorld::SetTeamLine(int team, float x) {
  StoreF32(image_->sanction.analyzeBlock.data(), kAnalyzeTeamLineOffset[team], x);
}

float PesWorld::Bearing(const uint8_t* from, const uint8_t* to) {
  return RunBearing(Bytes(), VaOf(from) + kManPosXOffset, VaOf(to) + kManPosXOffset);
}

float PesWorld::BearingOfPoints(float fromX, float fromZ, float toX, float toZ) {
  uint8_t* points = Bytes() + (kScratchVa - kWorldWindowVa);
  StoreF32(points, kPointXOffset, fromX);
  StoreF32(points, kPointZOffset, fromZ);
  StoreF32(points, kPointBytes + kPointXOffset, toX);
  StoreF32(points, kPointBytes + kPointZOffset, toZ);
  return RunBearing(Bytes(), kScratchVa, kScratchVa + kPointBytes);
}

void PesWorld::StagePress(int side, const PressFacts& f) {
  static_assert(kSideRecordBytes == kTeamRecordBytes, "the world's side record is GF's T");
  uint8_t* t = SideRecord(side);
  // T+0x78 is the selector's (Team::RunPesPassTarget, 0x1404FB2A0): it is not staged here.
  // T+0x7C is the MATCH_UP writer's (RunMatchUp): it is not staged here.
  t[kTeamArmedOffset] = f.armed;
  StoreU32(t, kTeamFrameOffset, f.frame);
  StoreU32(t, kTeamAttackLevelOffset, f.attackLevel);
  StoreU32(t, kSideTierOffset, f.teamLevelRaw);  // the level word: its reader 0x140A40BD0 answers 0 when +0xA29C is set
  t[kSideTierFlagOffset] = 0;
  SetAttackSign(side, f.attackSign);
  SetAttackAngle(side, f.attackAngle_deg);
  if (f.sheet != nullptr) std::memcpy(t + kTeamSheetOffset, f.sheet, kSheetBytes);
  for (int k = 0; k < kSlotsPerSide; ++k) {
    StoreU32(t, kSideUnitWordsOffset + sizeof(uint32_t) * k, f.roleClass[k]);
    StoreU32(t, kTeamRoleClassOffset + kTeamRoleClassStride * k, f.roleClass[k]);
    StoreF32(t, kTeamKeepXOffset + 12 * k, f.keepX[k]);
    // The swap partner words T+0x620 have no GF carrier: "no partner" (> 21) keeps the eval's refusal quiet. The mark partner words
    // T+0x558 are the dispatcher's mark pass's own state (RunPressDispatch), not staged.
    StoreU32(t, kTeamSwapPartnerOffset + sizeof(uint32_t) * k, kTeamNoMan);
    // The candidate table 0x140639830 enrols a man whose own action word P+0x5D0 is PRESS (docs/re/pes-re-press-life.md 5): PES's
    // action machine mirrors T+0xA2A0 into the man record, so the press the writer or coordinator marked keeps its man.
    if (uint8_t* man = ManRecord(side * kSlotsPerSide + k))
      StoreU32(man, kManActionOffset, LoadU32(t, kTeamActionOffset + sizeof(uint32_t) * k));
  }
  // MI+0x1748: the on-pitch bytes the press reads (writer body filter, candidate table). No other GF writer sets them, so the
  // caller borrows them for the press run (TeamAIController::PesPressTick): the carrier chain reads them too.
  uint8_t* mi = MatchInfo();
  for (int slot = 0; slot < kSlotCount; ++slot) mi[kMiOnPitchOffset + slot] = f.onPitch[slot] ? 1 : 0;
  StoreU32(mi, kMiPlayStateOffset, f.playState);
  SetMaOwner(side, f.holder);
  uint8_t* arg = reinterpret_cast<uint8_t*>(image_->press.arg[side].data());
  StoreU64(arg, 0, CtxVa(side));
  StoreU64(arg, 8, BrainVa(side) + kBrainSideCtxOffset);
  StoreU64(arg, 16, static_cast<uint64_t>(side));
}

void PesWorld::RunPressCoordinator(int side) {
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[1] = PressPpVa(side);  // rcx: PP
  s.gpr[2] = PressArgVa(side);  // rdx: {ctx, 0, side}
  s.gpr[8] = SideVa(side);      // r8: T
  ::pes_fn_140634470(s);
}

namespace {
constexpr uint64_t kStatsOffset = 0x750D0;    // FUN_140A3E8A0: E + 0x750D0
constexpr uint64_t kStatsStride = 0x59650;    // FUN_140535650: side * 0x59650
}  // namespace

void PesWorld::ConstructStats() {
  for (int side = 0; side < kSideCount; ++side) {
    if (!heap_) heap_.reset(new PesHeap());  // the constructor allocates its sub-objects through PES's allocator 0x1403FB410
    PesState s = NewCall(Bytes());
    heap_->Attach(s);
    AttachImageTables(s);
    const uint64_t entry = kStackVa + kStackBytes - kTurnFrameBytes;
    s.wr(entry, 0, 8);
    s.gpr[4] = entry;
    s.gpr[1] = EventsVa() + kStatsOffset + static_cast<uint64_t>(side) * kStatsStride;  // rcx: the side's block
    ::pes_fn_1408C6B80(s);
  }
}

void PesWorld::BuildTeamInfo() {
  if (!heap_) heap_.reset(new PesHeap());
  for (int side = 0; side < kSideCount; ++side) {
    PesSquadSide& squad = image_->squad[side];
    for (int k = 0; k < kSquadCount; ++k) {
      PesState s = NewCall(Bytes());
      heap_->Attach(s);
      AttachImageTables(s);
      const uint64_t entry = kStackVa + kStackBytes - kTurnFrameBytes;
      s.wr(entry, 0, 8);
      s.gpr[4] = entry;
      s.gpr[1] = SquadRecordVa(side, k);  // rcx: the record
      ::pes_fn_1408C7510(s);
      squad.pointers[k] = SquadRecordVa(side, k);
      if (k < kSlotsPerSide)
        StoreU32(squad.records.data() + static_cast<std::size_t>(k) * kSquadRecordBytes, kSquadRecordIdOffset,
                 static_cast<uint32_t>(side * kSlotsPerSide + k + 1));
    }
    PesState s = NewCall(Bytes());
    heap_->Attach(s);
    AttachImageTables(s);
    const uint64_t entry = kStackVa + kStackBytes - kTurnFrameBytes;
    s.wr(entry, 0, 8);
    s.gpr[4] = entry;
    s.gpr[1] = TeamInfoVa(side);       // rcx: the info record
    s.gpr[2] = static_cast<uint32_t>(side);
    s.gpr[8] = SquadPointersVa(side);  // r8: the record pointers
    ::pes_fn_140A3B3A0(s);
  }
}

void PesWorld::ResetEvents() {
  uint8_t* stats = reinterpret_cast<uint8_t*>(&image_->events) + kStatsOffset;
  const std::size_t bytes = static_cast<std::size_t>(kSideCount) * kStatsStride;
  const std::vector<uint8_t> kept(stats, stats + bytes);
  Events().Reset();
  std::memcpy(stats, kept.data(), bytes);
}

uint32_t PesWorld::StatsValue(int side, uint32_t stat, int col) {
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[1] = EventsVa() + kStatsOffset + static_cast<uint64_t>(side) * kStatsStride;  // rcx: the block
  s.gpr[2] = stat;                                                                    // edx
  s.gpr[8] = static_cast<uint32_t>(col);                                              // r8d
  ::pes_fn_1408C9190(s);
  return static_cast<uint32_t>(s.gpr[0]);
}

void PesWorld::RunPressWriter(int side) {
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[2] = PressArgVa(side);  // rdx: {ctx, 0, side}
  s.gpr[8] = SideVa(side);      // r8: T
  ::pes_fn_140536FC0(s);
}

void PesWorld::RunMatchUp(int side) {
  uint8_t* t = SideRecord(side);
  // FUN_140535C60 (0x14053... after FUN_140635AB0): last tick's MATCH_UP man is released before the writer picks again.
  const uint32_t last = LoadU32(t, kTeamSecondOffset);
  if (last < kSlotCount) {
    const uint32_t slot = last % kSlotsPerSide;
    if (LoadU32(t, kTeamActionOffset + sizeof(uint32_t) * slot) == kTeamActionMatchUp) {
      PesState s = NewCall(Bytes());
      s.gpr[1] = SideVa(side);  // rcx: T
      s.gpr[2] = slot;          // edx: the slot
      ::pes_fn_140A40820(s);
    }
    StoreU32(t, kTeamSecondOffset, kTeamNoMan);
  }
  // ponytail: the anime entry's {+0x1A, +0x1C} pair the writer's first loop tests (0x1C != 0 and 0x1A <= 0x1C) has no GF writer.
  std::array<std::array<uint8_t, 4>, kSlotsPerSide> pairs{};
  for (int k = 0; k < kSlotsPerSide; ++k) {
    uint8_t* anime = AnimeRecord(side * kSlotsPerSide + k);
    std::memcpy(pairs[k].data(), anime + kAnimeLoOffset, 2);
    std::memcpy(pairs[k].data() + 2, anime + kAnimeHiOffset, 2);
    const uint16_t lo = 0, hi = 1;
    std::memcpy(anime + kAnimeLoOffset, &lo, 2);
    std::memcpy(anime + kAnimeHiOffset, &hi, 2);
  }
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[2] = PressArgVa(side);  // rdx: {ctx, 0, side}
  s.gpr[8] = SideVa(side);      // r8: T
  ::pes_fn_140536210(s);
  for (int k = 0; k < kSlotsPerSide; ++k) {
    uint8_t* anime = AnimeRecord(side * kSlotsPerSide + k);
    std::memcpy(anime + kAnimeLoOffset, pairs[k].data(), 2);
    std::memcpy(anime + kAnimeHiOffset, pairs[k].data() + 2, 2);
  }
}

void PesWorld::RunPressDispatch(int side) {
  // The anime pair stand-in of RunMatchUp (its ponytail names the removal), for the writer inside the dispatcher.
  std::array<std::array<uint8_t, 4>, kSlotsPerSide> pairs{};
  for (int k = 0; k < kSlotsPerSide; ++k) {
    uint8_t* anime = AnimeRecord(side * kSlotsPerSide + k);
    std::memcpy(pairs[k].data(), anime + kAnimeLoOffset, 2);
    std::memcpy(pairs[k].data() + 2, anime + kAnimeHiOffset, 2);
    const uint16_t lo = 0, hi = 1;
    std::memcpy(anime + kAnimeLoOffset, &lo, 2);
    std::memcpy(anime + kAnimeHiOffset, &hi, 2);
  }
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[1] = BrainVa(side) + kBrainDispatcherOffset;  // rcx: param_1 = Y + 0x4200
  s.gpr[2] = PressArgVa(side);                        // rdx: {ctx, Y + 0x62B4, side, flag}
  s.gpr[8] = SideVa(side);                            // r8: T
  s.gpr[9] = image_->press.selector[side];            // r9: the selector's AL
  ::pes_fn_140535C60(s);
  for (int k = 0; k < kSlotsPerSide; ++k) {
    uint8_t* anime = AnimeRecord(side * kSlotsPerSide + k);
    std::memcpy(anime + kAnimeLoOffset, pairs[k].data(), 2);
    std::memcpy(anime + kAnimeHiOffset, pairs[k].data() + 2, 2);
  }
}

void PesWorld::ResetPress(int side) {
  PesState s = NewCall(Bytes());
  for (const PesTrapSegment& seg : imageTables_.segments) s.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
  s.gpr[1] = PressPpVa(side) - kDispatcherPpOffset;  // rcx: the dispatcher's param_1 (PP[2] is read at param_1 + 0x5C)
  s.gpr[2] = PressArgVa(side);                        // rdx: {ctx, 0, side}
  s.gpr[8] = SideVa(side);                            // r8: T
  ::pes_fn_140536690(s);
}

void PesWorld::RunPressOrders(int side) {
  for (int k = 0; k < kSlotsPerSide; ++k) {
    const uint8_t* t = SideRecord(side);
    const uint32_t action = LoadU32(t, kTeamActionOffset + sizeof(uint32_t) * k);
    if (LoadU32(t, kTeamOrderWordOffset + sizeof(uint32_t) * k) != kTeamOrderPress) continue;
    if (action == kTeamActionPress || action == kTeamActionDelay) continue;  // 0x140536011: `*word - 0x33 < 2` skips the slot
    image_->press.orderIndex = static_cast<uint32_t>(side * kSlotsPerSide + k);
    PesState check = NewCall(Bytes());
    for (const PesTrapSegment& seg : imageTables_.segments) check.mem.segs.push_back(PesMem::Seg{seg.va, seg.bytes});
    check.gpr[1] = CtxVa(side);               // rcx: the ctx (the argument struct's first word)
    check.gpr[2] = PressOrderIndexVa();       // rdx: &index
    ::pes_fn_14062AF10(check);
    PesState set = NewCall(Bytes());
    set.gpr[1] = SideVa(side);                // rcx: T
    set.gpr[2] = static_cast<uint32_t>(k);    // edx: the slot
    set.gpr[8] = (check.gpr[0] & 0xFF) != 0 ? kTeamActionDelay : kTeamActionPress;  // r8d: DELAY when another presser has the geometry
    ::pes_fn_140A42940(set);
  }
}

}  // namespace pes
