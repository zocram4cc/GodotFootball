// 0x140927470 (?, records, man) -> a record or 0, asked by 0x140928FC0 while a man thinks: which of the records holds for him now. A record's code
// is its first byte (bit 7: none); the table of places at main + 0x180 says which man has which place.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A3C950) X(140A66FF0) X(140A65DB0) X(140A65850) X(140A65B80) X(140A65900) X(140A65A90) X(140A65A00) X(140A62690) X(140479470)  \
  X(140A606E0) X(140A73E20) X(140A48910) X(140A6E130)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::man_record;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMain = 0x1436F3DC8, kPlaceBytes = 116, kPlaceBarred = 0xD, kPlaceMan = 0x20;
constexpr uint64_t kNoRecord = 0x1436F3908, kListener = 0x1434A2D50;
constexpr uint64_t kCaseOfCode = 0x140927A5C, kCaseTargets = 0x140927A50, kImage = 0x140000000;  // PES's switch over a record's code
constexpr uint32_t kBitTwo = 0x14092797C - kImage, kBitTwoAgain = 0x140927995 - kImage;

uint64_t Main() { return At<uint64_t>(kMain); }
int TeamOf(int man) { return man >= 11 ? 1 : 0; }

struct Asked {
  PesState& s;
  uint64_t table, records;
  int man;
  uint64_t clock = 0, places = 0, state = 0;

  int Place(int who) const {
    for (int i = 0; i < kNumbers.places; ++i)
      if (At<int32_t>(places + kPlaceBytes * i + kPlaceMan) == who) return i;
    return kNumbers.places;
  }
  uint64_t Record(int place) { return Call<uint64_t>(s, pes_fn_140A66FF0, records, place); }
  static int Code(uint64_t record) { return At<uint8_t>(record) < 248 ? At<uint8_t>(record) & 127 : 0; }

  // The man a record of these kinds names; true when it is somebody else.
  bool NamesAnother(uint64_t record) {
    const Numbers& n = kNumbers;
    const int kind = Call<int32_t>(s, pes_fn_140A65DB0, Code(record));
    alignas(16) uint8_t room[64] = {};
    uint64_t named = 0;
    if (kind == n.kind_with_3)
      named = Call<uint64_t>(s, pes_fn_140A65A00, record, AddressOf(room)) + 0xE;
    else if (kind == n.kind_with_4)
      named = Call<uint64_t>(s, pes_fn_140A65A90, record, AddressOf(room)) + 0x12;
    else if (kind == n.kind_with_7)
      named = Call<uint64_t>(s, pes_fn_140A65900, record, AddressOf(room)) + 0x10;
    else if (kind == n.kind_with_9)
      named = Call<uint64_t>(s, pes_fn_140A65B80, record, AddressOf(room)) + 9;
    else if (kind == n.kind_with_10)
      named = Call<uint64_t>(s, pes_fn_140A65850, record, AddressOf(room)) + 1;
    else
      return false;
    return int(At<uint8_t>(named)) != man;
  }

  uint64_t TellTheListener() {
    uint64_t object = At<uint64_t>(kListener);
    if (!Call<bool>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + 8)).fn, object)) {
      object = At<uint64_t>(kListener);
      Call(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + 0x10)).fn, object);
    }
    return kNoRecord;
  }

  bool HisTeamsChosen() { return Call<int32_t>(s, pes_fn_140A62690, table, TeamOf(man)) == man; }

  // A record of a team mate, its second half (+0x20), if one has a code.
  uint64_t OfAMate() {
    for (int i = 0; i < kNumbers.places; ++i) {
      const int32_t mate = At<int32_t>(places + kPlaceBytes * i + kPlaceMan);
      if (uint32_t(mate) > 21 || mate == man || TeamOf(mate) != TeamOf(man)) continue;
      const uint64_t record = Record(i);
      if (record != 0 && Code(record + 0x20) != 0) return record + 0x20;
    }
    return 0;
  }

  bool Watched() { return Call<bool>(s, pes_fn_140479470, places, man); }

  uint64_t Find() {
    if (uint32_t(man) > 21) return 0;
    state = At<uint64_t>(Main() + 0x1A8);
    clock = At<uint64_t>(Main() + 0x270);
    places = At<uint64_t>(Main() + 0x180);
    const int place = Place(man);

    if (Call<bool>(s, pes_fn_140A3C950, clock)) {
      const int own = Place(man);
      if (own < kNumbers.places && At<uint8_t>(places + kPlaceBytes * own + kPlaceBarred) == 0) {
        const uint64_t record = Record(place);
        return NamesAnother(record) ? TellTheListener() : record;
      }
      if (!HisTeamsChosen()) return 0;
      if (const uint64_t record = OfAMate()) return record;
    } else {
      const int32_t mode = At<int32_t>(clock + 0x11D4);
      if (mode == kNumbers.live_mode || mode == kNumbers.other_live_mode) {
        if (Watched()) return Record(place);
      } else if (Call<bool>(s, pes_fn_140A606E0, state)) {
        const bool his = At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, state)) == man;
        if (Watched() && place < kNumbers.places && At<uint8_t>(clock + man + 0x1329) != 0 && At<int32_t>(clock + 0x1340) != man) {
          if (his) {
            if (At<int32_t>(clock + 0x134C) == 8) return Record(place);
          } else {
            const int32_t other = At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, state));
            if ((other >= 11 && other < 22 ? 1 : 0) == TeamOf(man)) return Record(place);
          }
        }
      } else if (At<int32_t>(clock + 0x116C) == 2 && At<int32_t>(clock + 0x1168) != 9 && At<int32_t>(clock + 0x1554) != 1 && Watched()) {
        if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, state)) != man) return Record(place);
        const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, Main(), man);
        if (Call<bool>(s, pes_fn_140A6E130, int(At<int8_t>(body + 1)))) return Record(place);
      }
    }

    if (At<int32_t>(clock + 0x116C) != 3) return 0;
    if (At<int32_t>(clock + 0x1554) == 5) {
      if (HisTeamsChosen())
        if (const uint64_t record = OfAMate()) return record;
      if (At<int32_t>(clock + 0x1480) != 0) {
        for (int i = 0; i < 2; ++i) {
          const int32_t named = At<int32_t>(clock + 0x173C + 4 * i);
          if (uint32_t(named) > 21) continue;
          const int at = Place(named);
          if (at >= kNumbers.places) continue;
          const uint64_t record = Record(at);
          if (record == 0) continue;
          const uint32_t code = uint8_t(Code(record)) - uint32_t(kNumbers.first_code);
          if (code >= uint32_t(kNumbers.codes)) continue;
          const uint32_t target = At<uint32_t>(kCaseTargets + 4 * At<uint8_t>(kCaseOfCode + code));
          if (target != kBitTwo && target != kBitTwoAgain) continue;
          alignas(16) uint8_t room[64] = {};
          if ((At<uint8_t>(Call<uint64_t>(s, pes_fn_140A65A00, record, AddressOf(room)) + 0xC) & 4) == 0) continue;
          return At<int32_t>(clock + (i == 0 ? 5952 : 5948)) == man ? record : 0;
        }
      }
    }
    const int own = Place(man);
    if (own >= kNumbers.places || At<uint8_t>(places + kPlaceBytes * own + kPlaceBarred) != 0) return 0;
    return Record(place);
  }
};

void RecordOfTheMan(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // two registers and 0x78 bytes
  Asked asked{s, s.gpr[RCX], s.gpr[RDX], int32_t(s.gpr[R8])};
  s.gpr[RSP] -= kBelow;
  const uint64_t record = asked.Find();
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = record;
}

}  // namespace

PES_REPLACE_ANSWERS(140927470, RecordOfTheMan, 8, {s.gpr[RCX], 8})
