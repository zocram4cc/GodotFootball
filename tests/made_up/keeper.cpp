// What no match reaches of the goalkeeper group's small ones: lists, records and answers that need nothing of the match but memory.
#include "made_up.hpp"

using pes::made_up::Case;

// The four-number entry is filled the first time it is asked for: filled already, empty, and with something to fill.
MADE_UP(14063CCF0) {
  const uint64_t holder = c.Room(0x28), kept = c.Room(0x20, 0);
  c.Poke(holder + 0x20, kept);
  c.Poke(kept, uint64_t(c.Chance(0.3)));
  c.Poke(kept + 0x18, c.One<int64_t>({-1, 0, 1, 2, 7, 40}));
  c.Call(holder);
}
// The two spots change places, one spot with itself too.
MADE_UP(14063C4B0) {
  const uint64_t one = c.Room(64), other = c.Chance(0.1) ? one : c.Room(64);
  c.Call(one, other);
}
// Any man, none too; while the players think, since PES looks at his motion.
MADE_UP_AT(1406420B0, 142110C90) { c.Call(c.Room(0x20), c.Int(-1, 22)); }
// Rotations of a stretch of up to sixteen, the middle anywhere in it, both ends too.
MADE_UP(140A79180) {
  const uint64_t first = c.Room(8 * 16);
  const int64_t count = c.Int(0, 16), middle = c.Int(0, count);
  c.Call(first, first + 8 * middle, first + 8 * count);
}
MADE_UP(1421224C0) { c.Call(c.Room(0x200)); }
// A record of seventeen arguments; now and then the place handed in is the record's own.
MADE_UP(14050EE40) {
  const uint64_t record = c.Room(0x60), place = c.Chance(0.2) ? record + 0x34 : c.Room(16);
  const auto any = [&c] { return uint32_t(c.Int(0, 0x7FFFFFFF)); };
  c.Call(record, any(), any(), any(), any(), any(), place, any(), any(), any(), any(), any(), any(), any(), any(), any(), any());
}
// An object built with its block from PES's heap.
MADE_UP(1406AECF0) { c.Call(c.Room(0xE0)); }
// A place of a lane, any lane.
MADE_UP(14051C000) { c.Call(c.Room(16), c.Int(0, 255)); }
