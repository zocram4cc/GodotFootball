// Where PES asks for a man's think, its action and its command; what is replaced by the three parts beside this file.
#include "../pes_replace.hpp"
#include "act_adapter.hpp"
#include "choose_adapter.hpp"
#include "think_adapter.hpp"

namespace {

constexpr int RCX = 1, RDX = 2, R8 = 8, R9 = 9, RSP = 4;
// All of the man's record that a think of his writes: his brains, what he is told, his last order.
constexpr uint64_t kManRecordBytes = 0x1AC50, kWhyBytes = 4, kSixthArgument = 0x30, kRecordWritten = 0x1390, kRecordWrittenBytes = 0x20;

}  // namespace

PES_REPLACE(140929A00, pes::think::Ponder, {s.gpr[RCX], kManRecordBytes}, {s.gpr[R9] + kRecordWritten, kRecordWrittenBytes})
PES_REPLACE(14092A340, pes::think::Perform, {s.gpr[RCX], kManRecordBytes}, {s.gpr[R9] + kRecordWritten, kRecordWrittenBytes})
PES_REPLACE_ANSWERS(14092C9F0, pes::think::Choose, 4, {s.gpr[RCX], kManRecordBytes}, {s.gpr[RDX], kWhyBytes},
                    {*reinterpret_cast<const uint64_t*>(s.gpr[RSP] + kSixthArgument) + kRecordWritten, kRecordWrittenBytes})
