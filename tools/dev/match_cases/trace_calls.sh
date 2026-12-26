#!/bin/bash
# trace_calls.sh PROGRAM STATE SECONDS VA...: every call of these translated functions with PES's registers (VA in capitals, no 0x)
P=$1 D=$2 T=$3; shift 3; X=$(mktemp)
{ echo "set confirm off"; echo "handle SIGALRM SIGSEGV nostop noprint pass"
  for v in "$@"; do printf 'break _Z16pes_fn_%sR8PesState\ncommands\nsilent\nprintf "CALL %s rcx %%lx rdx %%lx r8 %%lx r9 %%lx ret %%lx\\n", ((long*)$rdi)[1], ((long*)$rdi)[2], ((long*)$rdi)[8], ((long*)$rdi)[9], *(long*)((long*)$rdi)[4]\ncont\nend\n' "$v" "$v"; done
  echo "run $D '$PES21_ROOT/PES2021.exe' '$PES21_ROOT' < /dev/null 2>&1 >/dev/null"; } > "$X"
nice -n19 timeout "$T" gdb -q -batch -x "$X" "$P" 2>&1 | grep -aE "^CALL|TEST|rror"; rm "$X"
