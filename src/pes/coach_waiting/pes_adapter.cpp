// 0x140A3F050 (rcx a list: a count, then entries of three words; edx a number): the entries that name the number in their second or third word are
// taken out and the rest move up. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

using pes::At;

enum { RCX = 1, RDX = 2 };
struct Entry {
  uint32_t kind, first, second;
};
constexpr uint32_t kNobody = 0xFF;

void Forget(PesState& s) {
  const uint64_t list = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[RDX]);
  uint32_t& count = At<uint32_t>(list);
  Entry* const entries = &At<Entry>(list + 4);
  Entry* entry = entries;
  while (entry != entries + count) {
    if (entry->second != number && entry->first != number) {
      ++entry;
      continue;
    }
    *entry = {0, kNobody, kNobody};
    for (Entry* next = entry + 1; next != entries + count; ++next) next[-1] = *next;
    --count;
  }
}

}  // namespace

PES_REPLACE(140A3F050, Forget, {s.gpr[RCX], 4 + sizeof(Entry) * pes::At<uint32_t>(s.gpr[RCX])})
