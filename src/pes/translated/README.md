# The ground the translated code runs on

The registers and memory of PES's functions that are not yet written by hand (`pes_state.hpp`, `pes_regs.hpp`, `pes_cond.inl`), the table that sends
indirect calls to them (`pes_dispatch.hpp`), and our own versions of the services PES's code asks of its runtime, such as its memory heap
(`pes_native.*`). The translator is in `tools/dev/translate`.
