# The order in which he thinks

What the man on the ball could do stands in a list, and he does the first thing on it that no rule forbids ([carrier_choice](../carrier_choice/README.md)).
**So this order is his preference.** PES's own rules, written by hand in place of translated functions.

| file | holds |
|---|---|
| `numbers.hpp` | how long a thought takes at each team level |
| `list.hpp`, `list.cpp` | the order, and when a thought is old enough. No address of PES's in them |
| `pes_adapter.cpp` | where PES asks, and what the rules read of its match |

First always: coached patterns, **shot, clearance**, feint, a mate who asks for it, a high ball first time, special passes. Then by his
[plan](../carrier_plan/README.md):

| plan | then |
|---|---|
| none | in front of goal, into space, one-two, forward (not once he is through). Nothing more once he is close to the goal |
| breakthrough, middle or curled shot | in front of goal, into space (unless he has the goal in front and in range), cross if he is out wide, forward, one-two |
| through pass | into space, in front of goal, forward, one-two |
| cross | into space until 3 m before the box, cross, early cross |
| long ball, change of sides, behind the line | only that |

At the end long ball, cross and safe pass, if the plan allows them. A goalkeeper has: who asks for it, short pass, pass, clearance.

**He needs time.** A pass or a clearance waits 1 s at team level 0, then 0.67, 0.5, 0.33, 0.17 s, and nothing at levels 5 and 6; nor once he has had the
ball for a second. A shot never waits.

## Proof

`pes_match_check` ([developing](../../../docs/developing.md)) with a development harness (not in the repository) that puts random situations into a
running match's memory: 0 of 147,132 lists and 0 of 152,082 waits differ, and every line here ran. Four stretches of play, 9,000 frames with two goals, are
the same with PES's functions and with ours, byte for byte.

Evidence: [pes-re-carrier-ai](../../../docs/re/pes-re-carrier-ai.md), sections 2 and 3.
