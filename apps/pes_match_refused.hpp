// PES_REFUSED=FILE (pes_match): the reads and writes PesState's lookup refuses, those no memory of the match holds. In this program every
// address is itself (SetUpCpu), so they are the ones of address 0 and of the upper half of the address space: the read gives 0 and the
// write is dropped, where the layer built with --identity-memory ends the program. PES's own code faults on each of them, so each is a
// place where the match's memory or the layer is not PES's. FILE holds a line for each kind, written anew after every frame that added to
// it: r or w, bytes, address, the calling code's offset in the program (addr2line -f -C -e PROGRAM names it), first frame, how often.
#pragma once
#include <cstdint>
#include <cstdio>
#include <map>
#include <tuple>

class RefusedAccesses {
 public:
  void Add(uint64_t address, unsigned bytes, bool write, uint64_t site, int frame) {
    Seen& seen = seen_[{write, bytes, address, site}];
    if (!seen.times++) seen.frame = frame;
    added_ = true;
  }
  // Writes the file if anything came since the last call; the first call always does, so that a run that refused nothing leaves it too.
  void Write(const char* path) {
    if (!added_) return;
    std::FILE* const out = std::fopen(path, "w");
    if (!out) return;
    std::fprintf(out, "# read or write, bytes, address, code offset, first frame, times\n");
    for (const auto& [kind, seen] : seen_) {
      const auto& [write, bytes, address, site] = kind;
      std::fprintf(out, "%c %u %#llx %#llx %d %llu\n", write ? 'w' : 'r', bytes, static_cast<unsigned long long>(address),
                   static_cast<unsigned long long>(site), seen.frame, static_cast<unsigned long long>(seen.times));
    }
    std::fclose(out);
    added_ = false;
  }

 private:
  struct Seen {
    int frame = 0;
    uint64_t times = 0;
  };
  std::map<std::tuple<bool, unsigned, uint64_t, uint64_t>, Seen> seen_;
  bool added_ = true;
};
