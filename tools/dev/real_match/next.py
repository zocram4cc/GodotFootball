"""gdb: WHO=addr STEP=n COUNT=k: from that step on, the next k writes that change the word: step, value, callers"""
import gdb, os
for c in ('set pagination off','set confirm off','set print thread-events off','handle SIGSEGV nostop noprint pass'): gdb.execute(c)
step=int(os.environ['STEP']); addr=int(os.environ['WHO'],16)&~3; count=int(os.environ.get('COUNT','2'))
b=gdb.Breakpoint('CompareWithReal'); b.condition='frame == %d'%step; gdb.execute('run',to_string=True); b.enabled=False
w=gdb.Breakpoint('*(unsigned int*)%#x'%addr, gdb.BP_WATCHPOINT, gdb.WP_WRITE)
for _ in range(count):
    gdb.execute('continue',to_string=True); f=gdb.newest_frame(); names=[]
    while f and len(names)<12:
        n=f.name() or ''
        if 'pes_fn_' in n or '::' in n: names.append(n.split('(')[0].replace('pes_fn_',''))
        f=f.older()
    print('NEXT step %d: %08x %s'%(int(gdb.parse_and_eval('g_frame_number')),int(gdb.parse_and_eval('*(unsigned int*)%#x'%addr)),' <- '.join(names)),flush=True)
    print('REGS',' '.join('%x'%(int(gdb.parse_and_eval('g_cpu.gpr[%d]'%i))&(2**64-1)) for i in range(16)),flush=True)
gdb.execute('kill',to_string=True)
