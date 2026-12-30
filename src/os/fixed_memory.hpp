// Memory at addresses a program names itself: PES's, which hold pointers to each other. A page counts as this process's from the moment it is laid
// and takes room only once it is touched.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace os {

// All of them take whole pages of 4 KiB. False: something lies there already.
bool LayZeros(uint64_t va, uint64_t bytes);
// The file's bytes from `offset` on; what is written to them stays in this process. The file must stay open.
bool LayFile(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset);
// The same over memory laid before.
bool LayFileOver(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset);

// True: the page is known to be all zeros without a look. False says nothing.
bool SurelyZeros(uint64_t page);
// Whether every page of the range is this process's.
bool Holds(uint64_t va, uint64_t bytes);
// A copy of memory that may not be there: false then.
bool TryRead(uint64_t va, void* to, size_t bytes);
// Lets this program change its own code there.
bool OpenCode(uint64_t va, size_t bytes);

// Before the first LayZeros: this program itself out of the way, and its stack as deep as PES's translated functions need. Linux starts it once
// more for that, with the arguments `argv`. False: refused.
bool KeepClear(char** argv);

}  // namespace os
