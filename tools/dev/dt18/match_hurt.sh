#!/bin/bash
# the match program under gdb: at the first contact that PES weighs for an injury, four men (places 3 and 5 of each side) get 255 on their damage counter
# match::Injury is the first argument of 140481D70: counter at +0xC + 0x18 * place, state at +0xDCC + 0x28 * place, place = 40 * side + number
exec 9>&1 8<&0
R=${REAL:?the match program}; X=$(mktemp); L=${HURT_LOG:-/dev/null}
A=; for a in "$@"; do A="$A '$a'"; done
cat > $X <<G
set confirm off
set debuginfod enabled off
handle all nostop noprint pass
handle SIGTRAP SIGINT stop
set \$n = 0
break _Z16pes_fn_140481D70R8PesState
commands
silent
set \$i = ((unsigned long*)\$rdi)[1]
if \$n == 0
set {float}(\$i + 0x18*3 + 0xC) = 255
set {float}(\$i + 0x18*5 + 0xC) = 255
set {float}(\$i + 0x18*43 + 0xC) = 255
set {float}(\$i + 0x18*45 + 0xC) = 255
end
set \$n = \$n + 1
printf "%d contact, states %d %d %d %d\n", \$n, *(int*)(\$i+0xDCC+0x28*3), *(int*)(\$i+0xDCC+0x28*5), *(int*)(\$i+0xDCC+0x28*43), *(int*)(\$i+0xDCC+0x28*45)
continue
end
run $A < /proc/$$/fd/8 > /proc/$$/fd/9
G
exec gdb -q -batch -x $X $R > $L 2>&1
