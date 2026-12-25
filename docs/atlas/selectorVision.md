# selectorVision.o (constant_team.bin)

**What it governs.** **How many men may make each kind of run at the same time.** Six kinds of run, five numbers each, one for each attack level.

**The strongest knobs**

1. `offerNum_spaceRunChance[]`: runs behind the last line.
2. `offerNum_diagonalRun[]`, `offerNum_lineBreak[]`: runs across and through it.
3. `offerNum_spaceRunCounter[]`: men who go forwards in a counter-attack.
4. `offerNum_spaceRunSecondLine[]`: midfielders who arrive late.

**Traps**

- The name says vision; it has nothing to do with sight or with a passer's eye.
- The index is the **attack level**: `[0]` all back, `[2]` normal, `[4]` all forward. A team in balance uses `[2]`, and `[3]` for the time a **Classic No. 10** has the ball.
- Overlapping runs of the full backs are not here: 1 from the exe, 2 above level 1.
- The number is a limit, not an order. Whether a man starts is decided in [spaceRun](spaceRun.md), [diagonalRun](diagonalRun.md) and the exe.
- Weak difficulty levels have no such runs at all, whatever stands here.

## The calculation

`140A4F520`, asked by `140600E40` and `140A53530` each time a run is chosen:

```
level = attack level;  one more, up to 4, while a Classic No. 10 has the ball  (for the chance run also with a False 9 carrying it)
may start  =  men of the team already on such a run  <  offerNum_...[level]
exceptions of the exe:   Tiki-Taka: no second line runs, no pulling away, one chance run at most
                         counter-attack after a save: 5 counter runs
```

In words: higher numbers send more men forwards together. More targets for the pass, fewer men behind the ball when it is lost.

## For the patch

| field | now | instead |
|---|---|---|
| `spaceRunChance[2..4]` 3 / 4 / 5 | One or two men more than stock go behind the line at once in balance and above. | |
| `lineBreak`, `diagonalRun`, `pullAway` | One man more each, from balance upwards. In sum up to four more runners at once at normal level. | For the same runs without an open midfield, keep `spaceRunChance` and take back `diagonalRun[2]`. |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `offerNum_diagonalRun[0..4]` | u32, men | +0x20+0x4i | +0x8+0x4i | live | `140A4F520` | Most men on a diagonal run. |
| `offerNum_lineBreak[0..4]` | u32, men | +0x40+0x4i | +0x1c+0x4i | live | `140A4F520` | Most men on a run that breaks the line. |
| `offerNum_pullAway[0..4]` | u32, men | +0x60+0x4i | +0x30+0x4i | live | `140A4F520` | Most men who pull away from their marker. |
| `offerNum_spaceRunChance[0..4]` | u32, men | +0x80+0x4i | +0x44+0x4i | live | `140A4F520` | Most men on a run behind the last line. |
| `offerNum_spaceRunCounter[0..4]` | u32, men | +0xa0+0x4i | +0x58+0x4i | live | `140A4F520` | Most men on a counter run. |
| `offerNum_spaceRunSecondLine[0..4]` | u32, men | +0xc0+0x4i | +0x6c+0x4i | live | `140A4F520` | Most men on a run from midfield. |

## Worth measuring

`offerNum_spaceRunChance[2]` 3 against 1 (offsides, shots, shots against).
