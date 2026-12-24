#!/bin/bash
# disassemble.sh VA BYTES: out of the memory image PES_EXE (file offset = VA - 0x140000000)
nice -n19 objdump -D -b binary -m i386:x86-64 -M intel --no-show-raw-insn --adjust-vma=0x140000000 --start-address=$1 --stop-address=$(($1+$2)) "$PES_EXE" | tail -n +8 | sed 's/^ *//' | grep -v "int3"
