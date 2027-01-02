#!/bin/bash
# next.sh NAME STEP ADDR [COUNT]: the next writes to a word from that step on, in ours
cd $PES_REAL_WORK; f=$(mktemp -u $PES_REAL_WORK/fn.XXXXXX); mkfifo $f; (zstd -dcf rec/$1.zst 2>/dev/null > $f) &
COUNT=$4 WHO=$3 STEP=$2 PES_REAL_CLOCK=rec/$1.zst.clock PES_REAL_REPLAY=rec/$1.zst.replay PES_REAL=$f timeout 500 gdb -q -batch -x next.py --args ./pes_match_real states/$1 $PES21_ROOT/PES2021.exe $PES21_ROOT 2>&1 </dev/null | grep -aE "^NEXT|^REGS|rror" | cut -c1-500; rm -f $f
