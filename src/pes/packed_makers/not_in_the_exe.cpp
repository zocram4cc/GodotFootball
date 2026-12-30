// Functions PES2021.exe does not hold as they run: the copy protection rewrites them, or a value they use, while the game runs. No match has ever
// reached one (docs/ports/pes-port-ExeDirect-handover.md). One that does ends with a message instead of going on with the wrong code.
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../pes_replace.hpp"

// pes_match's; the checks without a match have none.
[[gnu::weak]] std::string RecordedIn();
extern int g_frame_number;

namespace {

template <uint64_t kVa>
void NotInTheExe(PesState&) {
  std::fprintf(stderr,
               "pes_match: frame %d needs the function %#llx, which PES2021.exe does not hold as the running game does. Please tell the project: "
               "https://github.com/zocram4cc/GodotFootball/issues\n",
               g_frame_number, static_cast<unsigned long long>(kVa));
  if (const std::string file = RecordedIn ? RecordedIn() : ""; !file.empty()) std::fprintf(stderr, "pes_match: and send this file with it: %s\n", file.c_str());
  std::_Exit(1);
}

}  // namespace

PES_REPLACE_MISSING(14252E758, NotInTheExe<0x14252E758>)  // the end of a piece the 4chan Cup added, called by 0x14252E700
PES_REPLACE_MISSING(15AB9A0F0, NotInTheExe<0x15AB9A0F0>)  // named by 0x15595BAF0
PES_REPLACE_MISSING(15B123375, NotInTheExe<0x15B123375>)  // named by 0x144132308
PES_REPLACE_MISSING(144132308, NotInTheExe<0x144132308>)  // a piece of 0x14412DD20, which pes_adapter.cpp replaces
PES_REPLACE_MISSING(1441350D2, NotInTheExe<0x1441350D2>)  // another of it
PES_REPLACE_MISSING(143F0826D, NotInTheExe<0x143F0826D>)  // a piece of 0x143EFF170, replaced there too
PES_REPLACE_MISSING(15B173910, NotInTheExe<0x15B173910>)  // reads 0x15B8C6059 and 0x15AE75E24 and uses what it finds
// These load the value at 0x14ED0C930, which only the running game holds.
PES_REPLACE_MISSING(143DD29B3, NotInTheExe<0x143DD29B3>)
PES_REPLACE_MISSING(143DD2A6B, NotInTheExe<0x143DD2A6B>)
PES_REPLACE_MISSING(143FA6882, NotInTheExe<0x143FA6882>)
PES_REPLACE_MISSING(143FA6BE9, NotInTheExe<0x143FA6BE9>)
PES_REPLACE_MISSING(14459A60E, NotInTheExe<0x14459A60E>)
PES_REPLACE_MISSING(14459A7B9, NotInTheExe<0x14459A7B9>)
PES_REPLACE_MISSING(14459A91A, NotInTheExe<0x14459A91A>)
PES_REPLACE_MISSING(1445A34DA, NotInTheExe<0x1445A34DA>)
PES_REPLACE_MISSING(1445A3619, NotInTheExe<0x1445A3619>)
PES_REPLACE_MISSING(1445A3681, NotInTheExe<0x1445A3681>)
PES_REPLACE_MISSING(1445A3810, NotInTheExe<0x1445A3810>)
PES_REPLACE_MISSING(15AEB3042, NotInTheExe<0x15AEB3042>)
PES_REPLACE_MISSING(15B05A017, NotInTheExe<0x15B05A017>)
PES_REPLACE_MISSING(15B110C68, NotInTheExe<0x15B110C68>)
PES_REPLACE_MISSING(15B16FDD1, NotInTheExe<0x15B16FDD1>)
PES_REPLACE_MISSING(15B5AB9A5, NotInTheExe<0x15B5AB9A5>)
