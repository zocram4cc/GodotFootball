#!/bin/bash
# sent.sh NAME PIECE FROM TO MESSAGE: who of ours sends a message of that number in those steps
N=$PES_REAL_WORK; cd $N; d=states/p_$1_$2; P=$(printf %06d $2); [ -d $d ] || python3 restore.py $1 $(($2+1)) $d
py=$(mktemp $PES_REAL_WORK/sent.XXXXXX.py); cat > $py <<PP
import gdb
for c in ('set pagination off','set confirm off','set print thread-events off','handle SIGSEGV nostop noprint pass'): gdb.execute(c)
b=gdb.Breakpoint('CompareWithReal'); b.condition='frame == %d'%($3-$2); gdb.execute('run',to_string=True); b.condition='frame == %d'%($4-$2)
c=gdb.Breakpoint('pes_fn_141B4B560(PesState&)'); c.condition='(unsigned)g_cpu.gpr[2] == $5'
while True:
    gdb.execute('continue',to_string=True); f=gdb.newest_frame(); o=[]
    if 'CompareWithReal' in (f.name() or ''): break
    while f and len(o)<12:
        n=f.name() or ''
        if 'pes_fn_' in n or '::' in n: o.append(n.split('(')[0].replace('pes_fn_',''))
        f=f.older()
    print('SENT step %d: %s'%($2+int(gdb.parse_and_eval('g_frame_number')),' <- '.join(o)),flush=True)
gdb.execute('kill',to_string=True)
PP
f=$(mktemp -u $PES_REAL_WORK/fs.XXXXXX); mkfifo $f; (zstd -dcf seg/$1/$P.zst > $f 2>/dev/null) &
PES_REAL_CLOCK=rec/$1.zst.clock PES_REAL_FROM=$2 PES_REAL=$f timeout 250 gdb -q -batch -x $py --args ./pes_match_real $d $PES21_ROOT/PES2021.exe $PES21_ROOT 2>&1 </dev/null | grep -aE "^SENT|rror" | cut -c1-500; rm -f $f $py
