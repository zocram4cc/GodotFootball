# Our 23 extra player skills

PES 2021 gives a few real players abilities that no other player can have: Usain Bolt keeps up his top speed, Manuel Neuer plays far off his line, Ronaldinho has feints of his own.
PES does not list these abilities among its 41 player skills. Here they are skills like any other, and you can give them to any player.

The name in brackets is the player PES made the ability for. For some of them we only know their number in PES's database.
The last column says whether players controlled by the computer use the skill in a match. "Never seen" means that none of them did in the matches we examined.

## Running and positioning

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **All Out** (Usain Bolt, player 115894) | Runs at his full top speed even when he is not going for the ball. Everyone else then gets 93 % of theirs at most, and less when tired. | Yes |
| **Lurker** (Filippo Inzaghi, player 972) | A striker who may start a run at any moment. When PES pairs him with a second striker, he also waits at the edge of the box and is not called away to help elsewhere. | Yes |
| **Storming Full Back** (Roberto Carlos, player 1624) | A full back who overlaps more often: he also runs past the teammate on the ball in situations where PES holds others back. | Yes |
| **Sweeper Keeper** (Manuel Neuer, player 33185) | A goalkeeper who stands up to 42 m from his goal, where others stop at 20 m or less. He comes out for a loose ball if he is only just faster than the opponent; others want a lead of 10 to 30 %. | Yes |

## Defending

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **Box Crosser** (John Terry, player 2560) | Throws himself full length in front of a shot in the penalty area. Others block it standing or with a sliding leg. Despite the name, it has nothing to do with crosses. | Not examined yet |

## Shots, passes and free kicks

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **Thunder Free Kick** (Roberto Carlos, player 1624) | Hits free kicks at goal harder: 124 km/h instead of 106 in the one we measured. When they bend to one of the two sides, they also swerve more. | Rarely: only with a free kick at goal |
| **Curl Master** (David Beckham, player 815) | Hits curled long balls and free kicks with Beckham's own kick, and has his run-up. | Yes |
| **Nedved Drive** (Pavel Nedved, player 990) | Hits curled long balls with Nedved's own kick. | Yes |
| **Robben Drive** (Arjen Robben, player 3997) | Hits some long balls with a kick of his own, struck with the instep. | Never seen |
| **Outside Touch** (Robin van Persie, player 3582) | Plays some short passes with a kick of his own, with the outside of the foot. | Yes |

## First touch

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **Raw Strike** (Roberto Baggio, player 2344) | Never miscontrols a ball that comes from someone else. With other players the first touch can go off to one side, bounce up or run too far, depending on their Ball Control. Despite the name, it has nothing to do with shooting. | Yes |
| **Sole Trap** (Marcelo, player 34908) | Stops a high ball under the sole of his boot. Others can do that only with the right PES skills. Marcelo's sharp turn on the spot is included. | Yes; the turn was never seen |
| **Roulette Touch** (Andrés Iniesta, player 114584) | Spins away in a roulette with his first touch. Others need PES's Marseille Turn and Cut Behind & Turn together. | Yes |
| **Chapeau Touch** (Lorenzo Insigne, player 46235) | Flicks the ball over his opponent with his first touch. Others need PES's Heel Trick for that. | Never seen |
| **Sombrero Touch** (Diego Souza, player 34873) | Can lift the ball over his opponent as he takes it down, without having PES's Sombrero skill. | Never seen |

## Feints and turns

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **Joga Bonito** (Ronaldinho, player 1631) | Plays like Ronaldinho: his four feints with their follow-ups, his first touches, his long kick, free kick and penalty, and his way of falling. | Yes; the four feints were never seen |
| **Step Master** (Cristiano Ronaldo, player 4522) | Has Ronaldo's two feints and his two long kicks with the instep, and controls the ball with his back as he does. | Yes; the feints were never seen |
| **Feint Artist** (Neymar, player 40352) | Four of PES's feints become Neymar's versions, and he plays some double touches with the sole. | Rarely, and only the double touches |
| **Cut-in Touch** (Romário, player 1630) | Cuts to the side with a double touch. | Rarely |
| **Switch Turn** (Jorge Valdivia, player 9612) | Has two turns of his own. | Rarely |
| **Turning Lean** (Luís Figo, player 840) | Leans into his turns the way Figo does. | Yes |

## Falling

| Skill | What the player does | Used by the computer? |
|---|---|---|
| **Show Fall** (Neymar, player 40352) | Goes down the way Neymar does. | Never seen |

## No effect found

**Eighth Move** (Jefferson, player 43297): PES marks many of his movements as special, but we found nothing in its motion code that takes notice of the mark. Do not expect anything from this skill.

Many of these skills change the way a player moves. An effect on play has only been measured for All Out, Sweeper Keeper and Thunder Free Kick.
For Lurker and Storming Full Back we looked for one in more than ten matches each and could not show it.

## Giving a skill to a player

1. Take your teams out of your save, as one team file or as an EDIT folder ([your own teams](../../../docs/edit.md)).
2. In the team's file, under `skills`, write our skills beside PES's:

   ```
   skills
     20  "Some Name"  Goal Poacher | Heading, Lurker, Curl Master
   ```

3. Type the `export` line of [Starting a match](../../../docs/install.md#starting-a-match), then start the match with
   the folder or the file. Put your PES 2021 folder in the place of `DIR`:

   ```
   tools/godot.sh res://match/pes_match.tscn -- --pes21-root DIR --home 702 --away 721 --edit /path/to/my-edit
   tools/godot.sh res://match/pes_match.tscn -- --pes21-root DIR --home 702 --away 721 --home-file /path/to/702.team
   ```

Your EDIT save is not changed.

The same list can also hold `Star`: the crowd greets that player as one of PES's stars. In PES this happens only before a
penalty shoot-out, for the first taker who is a star or a very good finisher. A player's own goal celebration is chosen with `celebration` on the same line.

## For developers: how it works

PES keeps its 41 skills as one bit each in a player's row; ours take the bits it leaves unused, 41 to 63. When each comes up, traced through PES's code:
[pes-re-card-triggers](../../../docs/re/pes-re-card-triggers.md).

| file | holds |
|---|---|
| `skills.hpp`, `skills.cpp`, `names.hpp` | the skills, their names, and which man has which |
| `give.hpp`, `pes_adapter.cpp` | adds the bits when PES makes a man's row of the squad (`0x141FE9B00`); PES itself carries them on to the pitch and to who comes on; the rules |

So they count from the next match PES loads. A match that already stands, from a saved state, keeps the men it has.

What a skill does stands where the rule is, if the rule is by hand: All Out in [running](../running/README.md), coming out for a ball in
[keeper_rush](../keeper_rush/README.md). The other rules are still PES's own functions. `pes_adapter.cpp` answers them in the two functions that tell a
man's number (`0x140A62D90`, `0x140A641D0`), by the place that asks, and in the two that read PES's lists of single players.

PES's own man keeps what he has: where PES asks a man's number for one of these rules, one who has the skill answers with the number the rule was made for.
With no list given, a whole match equals PES's own functions byte for byte.

There is no bit left for a further skill; `Star` and the celebrations have none and are kept beside the skills.

That PES leaves the bits alone, and how it was proven: [pes-re-special-players](../../../docs/re/pes-re-special-players.md).

## For developers: what was measured

**Measured** in eight pairs of whole matches (757 against 721, five-minute halves): each man plays one match of a pair with the skill and one without.
The margins are 95 %. These are from before the skills were moved to one hook and Lurker grew from 6 places to 22; not measured again since.

- All Out: top speed off the ball +0.55 km/h (margin 0.14, from 26.8). Distance covered and time above 20 km/h: no change we could tell from chance.
- Sweeper Keeper: on average 2.8 m farther from his goal line (margin 0.4, from 8.6); for 95 % of the time within 21 m instead of 16.
- Thunder Free Kick: a free kick at goal leaves at 124 km/h instead of 106 (one real kick); more swerve with the outside of the foot.
- Feint Artist: computer players never asked for the first two of its feints, so there was nothing to measure in play.
- Lurker and Storming Full Back: PES's rules answer differently, but **no difference in play could be shown** (13 and 11 pairs of matches).

The figures: [pes-port-PlayerSkills](../../../docs/ports/pes-port-PlayerSkills.md).
