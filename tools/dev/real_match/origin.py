"""gdb: WHO=addr STEP=n: goes back along copies: the last write of the word in the step, and where a register pair says it was copied from, until none fits"""
import gdb, os
for c in ('set pagination off','set confirm off','set print thread-events off','handle SIGSEGV nostop noprint pass'): gdb.execute(c)
step=int(os.environ['STEP']); addr=int(os.environ['WHO'],16)
ARGS=os.environ.get('RUNARGS','')
def rd(a,t='unsigned int'):
    try: return int(gdb.parse_and_eval('*(%s*)%#x'%(t,a)))
    except gdb.error: return None
seen=set()
for hop in range(12):
    b=gdb.Breakpoint('CompareWithReal'); b.condition='frame == %d'%step; gdb.execute('run',to_string=True)
    before=rd(addr&~3); w=gdb.Breakpoint('*(unsigned int*)%#x'%(addr&~3), gdb.BP_WATCHPOINT, gdb.WP_WRITE); b.condition='frame == %d'%(step+1); last=None
    for _ in range(80):
        gdb.execute('continue',to_string=True); f=gdb.newest_frame()
        if f.name() and 'CompareWithReal' in f.name(): break
        names=[]
        while f and len(names)<10:
            n=f.name() or ''
            if 'pes_fn_' in n or '::' in n: names.append(n.split('(')[0].replace('pes_fn_',''))
            f=f.older()
        last=(rd(addr&~3),names,[int(gdb.parse_and_eval('g_cpu.gpr[%d]'%i))&(2**64-1) for i in range(16)])
        print('  write %08x %s'%(last[0],' <- '.join(names[:7])),flush=True)
    gdb.execute('kill',to_string=True); gdb.execute('delete',to_string=True)
    print('HOP',hop,'%x'%addr,'before %08x after %s'%(before,last and '%08x'%last[0]),flush=True)
    if not last: break
    val=last[0]; r=last[2]; cand=[]
    print('REGS',' '.join('%x'%x for x in r),flush=True)
    break
