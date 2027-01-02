#!/bin/bash
# patfn.sh NAME PIECE STEP FUNCTION [N]: as atfn.sh, from a piece's state
N=$PES_REAL_WORK; cd $N; d=states/p_$1_$2; P=$(printf %06d $2); [ -d $d ] || python3 restore.py $1 $(($2+1)) $d; ln -sfn ../seg/$1/$P.zst rec/p_$1_$2.zst; export PES_REAL_FROM=$2; bash ./atfn.sh p_$1_$2 $(($3-$2)) $4 $5
