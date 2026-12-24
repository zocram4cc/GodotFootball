# The dive

A man throws himself down (`0x1405B83B0`, asked every tick while no foul is pending), written by hand in place of the translated function.

| file | holds |
|---|---|
| `dive.hpp`, `dive.cpp` | was he brought down after all? No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, what the rule reads of its match, and the foul it makes |

It is simulation, a yellow card, unless the nearest opponent has just touched him: a tackle or a slide whose foot, and whose man, are within 1.25 m of
the diver at most 3 (a slide: 15) 54ths of a second after its contact, or a goalkeeper's save as near. Then it is a plain foul, or a penalty, without
advantage. In his own box nobody looks. PES's code also throws a die here; its seed is the same every time and the answer always no, so there is none.

Proof: `pes_match_check` ([developing](../../../docs/developing.md)): 0 of 1,751 calls differ in play, where nobody dived; 0 of 20,864 random dives a
development harness (not in the repository) put into a running match's memory. Every line here ran.
Evidence: [pes-re-duels-fouls](../../../docs/re/pes-re-duels-fouls.md), section 2.8.
