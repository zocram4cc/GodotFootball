#!/bin/bash
# porigin.sh NAME PIECE STEP ADDR: who of ours writes the word in that step; started from the piece's state (kept in states/p_NAME_PIECE)
N=$PES_REAL_WORK; cd $N; d=states/p_$1_$2; P=$(printf %06d $2)
[ -d $d ] || python3 restore.py $1 $(($2+1)) $d
f=$PES_REAL_WORK/fifo.$$; mkfifo $f; (zstd -dcf seg/$1/$P.zst > $f 2>/dev/null) &
PES_REAL_FROM=$2 WHO=$4 STEP=$(($3-$2)) PES_REAL_CLOCK=rec/$1.zst.clock PES_REAL=$f timeout 250 gdb -q -batch -x origin.py --args ./pes_match_real $d $PES21_ROOT/PES2021.exe $PES21_ROOT 2>&1 </dev/null | grep -aE "^  write|^HOP|^REGS|rror" | cut -c1-600; rm -f $f
