# Handover (KeeperDive, 1-1-27)

Read and written by hand, **nothing built or compared** (syntax check only): the modules `keeper_dive`, `keeper_asks`, `thought_of_kind`, `play_ticks`,
`path_length`, `held_by_motion`, `man_velocity`, `zone_ahead_of_man`, `may_go_there`, `open_lanes`, `way_to_target`, `run_into_the_middle`,
`free_to_break`, `weigh_the_runner`, `ticks_to_run`, `run_is_over`, `run_across_is_open`, `somebody_cuts_it_out`, `match_picture`, `spot_at_man`,
`empty_ten`, `watch_of_man`, `ball_across_goal`, `set_man_down`, `mate_by_kind`, `ask_the_line`, `spot_records`.

Next: build, `pes_match_check`, coverage, whole matches.

Look first at:
- `0x140A6C6D0` is also replaced on `Bearings-wip`, `0x140A53690` on `Tackle-wip`: keep one of each.
- `keeper_dive`: the stack places lent to callees (`Saving`, `RoundHim`, `Preparing`), above all in `save.hpp`'s way through `0x14210BE70`.
- `set_man_down`: PES ends in a jump to `0x141EBD7E0`; what it reads of `r8` and `r9` was not checked.
- `ask_the_line`, `zone_ahead_of_man`: what the last callee answers is passed on; its width is guessed as one byte.
- `match_picture`, `set_man_down`: the written ranges named for the check are narrower than what the callees write.
