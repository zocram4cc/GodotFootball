# reaction.o (constant_player.bin)

**What it governs.** One switch in the list of quick answers that every man goes through each frame: take the ball, tackle, slide, block and so on.

## The calculation

`140A06DD0` walks a list of 17 answers in the exe, in fixed order, and takes the first that is possible. Two of them are marked in that list: the **slide** (`140971B60`), and in a second, shorter list
the cutting out of a ball (`1409F8220`).

```
thinkWaitTimer on:   a man whose order is to stand and wait passes over the marked answers
```

In words: on, a waiting defender does not slide of his own accord. Off, he does.

**Trap.** The name speaks of a time. It is none.

## For the patch

Worked out from the code with the installed values. What it changes over a whole match is known only where this page says *measured*.

| installed | what the code makes of it | other values |
|---|---|---|
| `thinkWaitTimer` 0 | Men who are told to stand off may slide. The value is a switch, not a time. |  |

## Fields

| field | type, unit | in file | in memory | state | read by | what it does |
|---|---|---|---|---|---|---|
| `thinkWaitTimer` | bool, switch | +0x0 | +0x8 | live | `140A06DD0` | On, stock: men told to wait do not slide. Off: they do, more slides from standing defenders. |
