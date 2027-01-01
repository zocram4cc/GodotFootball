# Four small functions of the marking

- `0x140529430`: how many of a side press (the team's count, not below nought; in restarts of kind 5 not above two instead).
- `0x140529C00`: the word the record keeps for a man of the first eleven (nought from the twelfth on).
- `0x140529CF0`: the byte of the record's 11×11×11 table for three places in a side.
- `0x14052F460`: for the eleven places of a side, the order object is given 0xFF for the place, and whoever has the role 0x36 loses it (gives orders;
  not compared by `pes_match_check`).

**UNPROVEN: not built, not compared.**
