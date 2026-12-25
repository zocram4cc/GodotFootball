# injury.o (constant_match.bin)

**What it governs.** Not known. The names would point to: the damage of an injury by severity and by kind. That is no evidence. We found no code that asks for it. Injuries are
decided by numbers in the exe.

**The strongest knobs:** none.

**Trap.** Values here can be changed freely and no injury will be more or less likely for it. If you want fewer or milder injuries,
the numbers to change are the ones below, in the exe.

**Run:** with this object scrambled a whole match stayed the same, picture by picture. But nobody was hurt in it; a match with an injury is still to be played.

## What decides an injury instead

All of it is in the exe, seen in code (docs/re/pes-re-stamina-drain.md section 6). It runs at each contact that PES reports as
one that can hurt.

```
damage = 50 (100 when he already lies or falls) * (0.7 + 0.3 * his speed / 25) * (0.7 + 0.3 * the other's speed / 25)
         * 1 (sliding), 0.8 (tackle) or 0.5 (else) * 0.75 .. 1.25 by the angle (0.2 when the other stands)
         * 0.5 with a chance of 30, 50 or 70 percent for Injury Resistance 1, 2 or 3
over 85: with a chance of 5 or 2 percent for Injury Resistance 1 or 2 the damage is 200; never for 3
```

In words: speed, a sliding opponent and a bad angle hurt more; a tough man often takes only half; and a hard knock can, rarely, be
the bad one at once.

```
sum of all knocks in the match:   150 = hurt, plays on;   200 = injured, must be treated or changed
```

In words: knocks add up over the whole match and never wear off, so the injury mostly comes to the man who has been kicked all day.

## How this fits with the older reports

`docs/re/pes-re-injury-fatigue.md` 1.3, `pes-re-leftovers-2.md` 2 and `pes-re-misc-leftovers.md` 2 left the reader of this object open. What
has changed since:

- The registry has **two** functions that hand out an object by number, not one: `141E5D4C0`, called from 149 places, was not in those
  searches. Number 11, this object, is asked for at neither, also where the number is computed: those places ask for stadiums, tutorials and position tables.
- The registration that `leftovers-2` looked for is a plain table at `142B48CA0`, 234 pairs of file path and factory; this object is entry
  11 of it.
- The table in memory hangs on `1437F4808` and is empty in the menus, full in a match, as `misc-leftovers` supposed. In the memory
  image of a running match nobody but that table holds a pointer to this object.
- The ten numbers are not pairs of minimum and maximum, as `injury-fatigue` guessed: PES's own loader names each of them.

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `dummy` | u32 | +0x0 | +0x8 | no reader found | - | No reader found. |
| `levelDamageMicro` | u32 | +0x4 | +0xc | no reader found | - | No reader found. By name the damage of a small, minor, middle and serious injury. |
| `levelDamageMiddle` | u32 | +0x8 | +0x10 | no reader found | - | as the row above |
| `levelDamageMinor` | u32 | +0xc | +0x14 | no reader found | - | as the row above |
| `levelDamageSerious` | u32 | +0x10 | +0x18 | no reader found | - | as the row above |
| `symptomDamageBruise` | u32 | +0x14 | +0x1c | no reader found | - | No reader found. By name the damage by kind: bruise, fracture, inflammation, wound, ligament, torn muscle. |
| `symptomDamageFracture` | u32 | +0x18 | +0x20 | no reader found | - | as the row above |
| `symptomDamageInflammation` | u32 | +0x1c | +0x24 | no reader found | - | as the row above |
| `symptomDamageLaceration` | u32 | +0x20 | +0x28 | no reader found | - | as the row above |
| `symptomDamageLigament` | u32 | +0x24 | +0x2c | no reader found | - | as the row above |
| `symptomDamageTearMuscle` | u32 | +0x28 | +0x30 | no reader found | - | as the row above |
