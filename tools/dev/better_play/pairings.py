#!/usr/bin/env python3
"""pairings.py: 40 pairings of 80 teams of the 4chan Cup's install, each team once, as HOME AWAY SEED LEVEL, at Super Star and Legend.

Every variant plays the same list, so that a difference is not the teams'. The first ten pairings already mix them well.
"""
import random

BOARDS, OTHERS, LEVELS = range(701, 771), range(771, 781), (5, 6)
SHUFFLE = 311226

teams = list(BOARDS) + list(OTHERS)
random.Random(SHUFFLE).shuffle(teams)
for n in range(0, len(teams), 2):
    for level in LEVELS:
        print(teams[n], teams[n + 1], n // 2 + 1, level)
