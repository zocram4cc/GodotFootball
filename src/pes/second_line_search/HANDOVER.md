# Hand-over (branch `Support-wip`)

Written from the translated text only. Every file passes a syntax check; nothing was built, linked, compared or run.

Next: build; `tools/dev/translate/check_calls.py` (arguments left out); `pes_match_check` per function; then coverage and whole matches.

Look here first when a comparison differs:
- `room` (`0x1405A3080`) and `crossing` (`0x1405A2850`): long float chains; the order of questions was read by hand.
- The guessed argument lists of callees: `0x1405A4790`, `0x14069CD40`, `0x140A4E720`, `0x140A75740`, `0x14159EFF8`, `0x140A72E70`.
- `match_snapshot`, `order_turnover`, `aim_point`, `slots_reset` write more than their check ranges name.
- `slots_reset` calls an object's method by pointer.
- `0x140A71560` (called twice by `0x14060C720`) writes nothing and is not called.

Not written: `0x140A592C0`. It is an integrity check (a hidden value with a hash that ends the program when it does not match), which the
protection boundary forbids rebuilding. Asked by `0x140922DD0`, `0x140923060`, `0x14092FAD0`.
