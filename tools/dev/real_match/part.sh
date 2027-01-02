#!/bin/bash
# part.sh NAME: what there is so far of a recording, from kick-off, beside ours
cd $PES_REAL_WORK; f=$(mktemp -u $PES_REAL_WORK/ff.XXXXXX); mkfifo $f; (zstd -dcf rec/$1.zst > $f 2>/dev/null) &
PES_REAL_CLOCK=rec/$1.zst.clock PES_REAL_REPLAY=rec/$1.zst.replay PES_REAL=$f nice -n 2 ./pes_match_real states/$1 $PES21_ROOT/PES2021.exe $PES21_ROOT </dev/null 2>$PES_REAL_WORK/$1.part.cmp >/dev/null; rm -f $f; python3 parts.py $1 ${2:-6} $PES_REAL_WORK/$1.part.cmp | cut -c1-600
