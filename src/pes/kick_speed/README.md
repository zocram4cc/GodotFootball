# How hard he can hit it

PES first says between which two speeds a kick of this kind lies, for this man, in this moment. The gauge, or the distance of a pass, then picks a speed
between them.

| what | does |
|---|---|
| The kind of kick | a row of PES's own table gives the two speeds. **With the instep 30 to 97.5 km/h; with momentum 118.** He has momentum if he ran faster than 12 km/h when he chose the kick, or if his swing has lasted 0.2 s. The long inside kick reaches 83 or 87, the heel 45, a header 35 to 47.5 |
| Kicking Power | with the instep a weak man lacks up to 25 km/h of the hardest shots (7.5 without momentum). Kicking Power counts squared: 40 has nothing, 70 less than a third, 95 nearly all. In the last quarter of the gauge a shot gets most of it back |
| Direction | a hard ball sent across his body is softer: at 45 degrees up to an eighth, at 90 a quarter, at 135 up to 40 %. Kicking Power and luck decide how much of that he loses |
| Weaker foot | never over 100 km/h, plus 7 for each step of Weak Foot Usage |
| The ball that comes to him | flies off faster, the more he sends it straight back where it came from; up to 70 km/h of its speed count |
| **Hit full** | if that ball adds more than 3.5 km/h to a drive with the instep, the drive goes half way from what he could to near 118 (122 with momentum), less for a volley |
| Run-up | a hard drive straight ahead loses up to a fifth if he does not run towards the target |
| An opponent on him | takes up to 17 % off a hard kick, by Physical Contact, his against the opponent's |
| Headers | never over 70 km/h, with the chest 45 |

`numbers.hpp` holds the values, `speed.cpp` the rules in this order, `pes_adapter.cpp` reads PES's memory.

One thing is not understood: PES adds 10 km/h while the ball's byte +0x2924 is set (`unknown_2924`).

## Proof

It replaces `0x14071ECF0`. Compared with PES's by `pes_match_check` on the calls of two stretches of a match and on 34,000 random kickers, balls and
opponents: equal to the last bit, the dice drawn alike, every line run.
