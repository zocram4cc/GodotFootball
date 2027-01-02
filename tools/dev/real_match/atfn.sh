#!/bin/bash
# atfn.sh STATE STEP FUNCTION [N]: registers as FUNCTION begins in that step, and who calls it
N=$PES_REAL_WORK; cd $N; f=$PES_REAL_WORK/fifo.$$; mkfifo $f; (zstd -dcf rec/$1.zst > $f 2>/dev/null) &
cat > $PES_REAL_WORK/atfn.$$.py <<P
import gdb
for c in ('set pagination off','set confirm off','handle SIGSEGV nostop noprint pass'): gdb.execute(c)
b=gdb.Breakpoint('CompareWithReal'); b.condition='frame == $2'; gdb.execute('run',to_string=True)
c=gdb.Breakpoint('pes_fn_$3(PesState&)'); b.condition='frame == $2+1'
for _ in range(${4:-4}):
    gdb.execute('continue',to_string=True); f=gdb.newest_frame()
    if 'CompareWithReal' in (f.name() or ''): break
    r=[int(gdb.parse_and_eval('g_cpu.gpr[%d]'%i))&(2**64-1) for i in range(16)]; x=[float(gdb.parse_and_eval('((float*)&g_cpu.xmm[%d])[0]'%i)) for i in range(4)]
    o=[]
    while f and len(o)<7: o.append((f.name() or '?').split('(')[0].replace('pes_fn_','')); f=f.older()
    print('CALL',' '.join('%s=%x'%(n,v) for n,v in zip('ax cx dx bx sp bp si di r8 r9 r10 r11'.split(),r)),'x',x,' <- '.join(o),flush=True)
gdb.execute('kill')
P
PES_REAL=$f timeout 200 gdb -q -batch -x $PES_REAL_WORK/atfn.$$.py --args ./pes_match_real states/$1 $PES21_ROOT/PES2021.exe $PES21_ROOT 2>&1 </dev/null | grep -aE "^CALL|rror" | cut -c1-420; rm -f $f $PES_REAL_WORK/atfn.$$.py
