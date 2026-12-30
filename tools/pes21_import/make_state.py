#!/usr/bin/env python3
"""The start state of the match program, made by PES's own start: no running PES is needed.

Usage: make_state.py PES_ROOT IMAGE STATE_DIR [--program build/apps/pes_match_emulate]

PES_ROOT: your PES 2021 folder. IMAGE: its PES2021.exe, or a dump of the running game (dump_image.py). STATE_DIR gets PES waiting in its menu before
a match, with your own teams from Documents/KONAMI (only read). A state that is newer than your saves and the program stays as it is. Takes about a
minute and 4 GB.

First a blank state is laid down: the image gives everything but the program's variables; those come from PES2021.exe, as Windows lays them down
(.data, its tail zero). The slots of the program's imports get an address a function, where the image holds none. Beside them stand one thread's
block, its thread-local variables and an empty stack. The program then runs PES's start on it.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pes_image import IMAGE_BASE, Image  # noqa: E402

PAGE = 0x1000
DATA = b".data"
IMPORT_DIRECTORY, TLS_DIRECTORY = 1, 9  # their numbers among the data directories of the file's header
# PES's own import table, in .rdata, with its slots at 0x14252F000. The header names another, whose slots are in .tls$. In the running game both
# hold the same addresses; in PES2021.exe each slot holds its own function's name.
OWN_IMPORTS = 0x143394CD8
# Where the addresses begin of the functions no Windows has given one: no code lies there, and the match program's own such addresses are elsewhere.
STAND_INS = 0x6FFD00000000
# Windows holds each of these as one function, and the match program knows it under the second name.
SAME_FUNCTION = {
    "api-ms-win-crt-convert-l1-1-0.dll!atoi": "api-ms-win-crt-convert-l1-1-0.dll!atol",
    "msvcrt.dll!memcpy": "vcruntime140.dll!memcpy",
    **{"msvcp140.dll!?%s@?$basic_streambuf@DU?$char_traits@D@std@@@std@@%s" % (name, rest): "msvcp140.dll!?_Unlock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ"
       for name, rest in (("_Lock", "UEAAXXZ"), ("imbue", "MEAAXAEBVlocale@2@@Z"))},
    "msvcp140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z":
        "msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z",
}
THREAD = 0x7F0000000           # where the thread's block, its variables and its stack go: nothing of PES's lies there
STACK_BYTES = 0x800000
STACK_ROOM = 0x1000            # left free above the first call
(TEB_STACK_BASE, TEB_STACK_LIMIT, TEB_SELF, TEB_TLS, TEB_PEB) = (0x08, 0x10, 0x30, 0x58, 0x60)
TLS_POINTERS = 64
RSP = 4
MXCSR_START = 0x1F80           # every exception masked, as Windows starts a thread
FLAGS_START = 0x202
HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE, "../../build-windows/apps/pes_match_emulate.exe" if os.name == "nt" else "../../build/apps/pes_match_emulate")
PLAIN_PLACES = os.path.join(HERE, "plain_places.txt")  # tools/dev/packed_places.py's: PES's own code among the packer's
EXE = "PES2021.exe"
SAVES = "KONAMI/eFootball PES 2021 SEASON UPDATE"  # in the user's folder of documents
SAVE_FILES = ("SYSTEM00000000", "EDIT00000000")
IMPORTS = "imports.txt"        # what marks a state as one of ours, too
FRAMES_MOST = 5000             # the menu before the match comes at frame 647
SECONDS_MOST = 900


def up(value):
    return (value + PAGE - 1) // PAGE * PAGE


class File(Image):
    """PES2021.exe as in memory, with what the start needs of its headers."""

    def at(self, va, size):
        held = self.pread(size, va - IMAGE_BASE)
        if len(held) != size:
            raise SystemExit("the file has nothing at %#x" % va)
        return held

    def directory(self, number):
        return IMAGE_BASE + struct.unpack("<I", self.pread(4, self.optional + 112 + 8 * number))[0]

    def text(self, va):
        most = 512
        return self.at(va, most).split(b"\0")[0].decode()

    def imports(self, library):
        """(slot, "library!function") of what the import table at `library` takes from Windows."""
        while True:
            names, _, _, name, slots = struct.unpack("<5I", self.at(library, 20))
            if not name:
                return
            for i in range(1 << 16):
                entry = struct.unpack("<Q", self.at(IMAGE_BASE + (names or slots) + 8 * i, 8))[0]
                if not entry:
                    break
                function = "#%d" % (entry & 0xFFFF) if entry >> 63 else self.text(IMAGE_BASE + entry + 2)
                yield IMAGE_BASE + slots + 8 * i, self.text(IMAGE_BASE + name).lower() + "!" + function
            library += 20

    def tls(self):
        directory = self.directory(TLS_DIRECTORY) - IMAGE_BASE
        begin, end, index, _, zeros, _ = struct.unpack("<QQQQII", self.at(IMAGE_BASE + directory, 40))
        return self.at(begin, end - begin) + bytes(zeros), index


def bind(exe, held):
    """(slot, address, name) of every slot the program takes a Windows function through. A dump of the running game holds Windows' addresses; in
    PES2021.exe a slot holds its function's name or number, and gets an address of ours, one for each function."""
    addresses, slots = {}, []
    for table in (OWN_IMPORTS, exe.directory(IMPORT_DIRECTORY)):  # of two names for one address, the program takes the later: the header's table
        for slot, name in exe.imports(table):
            value = struct.unpack("<Q", held.pread(8, slot - IMAGE_BASE))[0]
            function = SAME_FUNCTION.get(name, name)
            if not 1 << 32 <= value < 1 << 63:  # an address in memory is above the 4 GB a name's place lies in, and under an ordinal's mark
                value = addresses.setdefault(function, STAND_INS + 16 * len(addresses))
            slots.append((slot, value, name))
    return slots


def lay_down_blank(exe_file, image, to):
    exe, held = File(exe_file), Image(image)
    os.makedirs(to)
    _, va, size = next(s for s in exe.sections if s[0] == DATA)
    data = bytearray(exe.at(IMAGE_BASE + va, up(size)))
    data_at = IMAGE_BASE + va
    variables, index = exe.tls()
    struct.pack_into("<I", data, index - data_at, 0)

    teb, peb, pointers, block = THREAD, THREAD + 2 * PAGE, THREAD + 3 * PAGE, THREAD + 4 * PAGE
    stack = block + up(len(variables)) + PAGE
    top = stack + STACK_BYTES
    thread = bytearray(top - THREAD)
    for field, value in ((TEB_STACK_BASE, top), (TEB_STACK_LIMIT, stack), (TEB_SELF, teb), (TEB_TLS, pointers), (TEB_PEB, peb)):
        struct.pack_into("<Q", thread, field, value)
    struct.pack_into("<Q", thread, pointers - THREAD, block)
    thread[block - THREAD:block - THREAD + len(variables)] = variables

    slots = bind(exe, held)
    ours = {data_at: data}  # the image's pages the state holds itself, by their addresses
    for page in sorted({slot // PAGE * PAGE for slot, _, _ in slots}):
        ours[page] = bytearray(held.pread(PAGE, page - IMAGE_BASE))
    for slot, value, _ in slots:
        struct.pack_into("<Q", ours[slot // PAGE * PAGE], slot % PAGE, value)

    end = IMAGE_BASE + held.size // PAGE * PAGE
    with open(to + "/mem.bin", "wb") as mem, open(to + "/native_maps.txt", "w") as maps:
        at = IMAGE_BASE
        for start, pages in sorted(ours.items()) + [(end, b"")]:
            if start > at:
                maps.write("%x %x %x 1\n" % (at, start - at, at - IMAGE_BASE))
            if pages:
                maps.write("%x %x %x 0\n" % (start, len(pages), mem.tell()))
                mem.write(pages)
            at = start + len(pages)
        maps.write("%x %x %x 0\n" % (THREAD, len(thread), mem.tell()))
        mem.write(thread)
    registers = [0] * 16
    registers[RSP] = top - STACK_ROOM
    with open(to + "/native_ctx.bin", "wb") as ctx:  # CapturedContext: entry, ret, teb, flags, mxcsr, 16 registers, 16 of 128 bits
        ctx.write(struct.pack("<5Q", 0, 0, teb, FLAGS_START, MXCSR_START) + struct.pack("<16Q", *registers) + bytes(16 * 16))
    open(to + "/start.txt", "w").close()
    with open(os.path.join(to, IMPORTS), "w") as imports:
        imports.writelines("%x %x %s\n" % line for line in slots)


def documents():
    if os.name != "nt":
        return os.path.join(os.path.expanduser("~"), "Documents")
    import ctypes  # Windows keeps the folder where the user has put it
    personal, path = 5, ctypes.create_unicode_buffer(260)
    ctypes.windll.shell32.SHGetFolderPathW(None, personal, None, 0, path)
    return path.value


def saves_folder():
    """The folder of the account that played last, "" without one: apps/pes_match_boot_folders.cpp's choice."""
    if os.environ.get("PES_SAVES"):
        return os.environ["PES_SAVES"]
    root = os.path.join(documents(), SAVES)
    folders = [os.path.join(root, account, "save") for account in os.listdir(root)] if os.path.isdir(root) else []
    played = [f for f in folders if os.path.exists(os.path.join(f, SAVE_FILES[0]))]
    return max(played, key=lambda f: os.path.getmtime(os.path.join(f, SAVE_FILES[0])), default="")


def main():
    parser = argparse.ArgumentParser(usage=__doc__)
    parser.add_argument("root"), parser.add_argument("image"), parser.add_argument("state")
    parser.add_argument("--program", default=PROGRAM)
    a = parser.parse_args()
    exe, saves, state = os.path.join(a.root, EXE), saves_folder(), a.state.rstrip("/")
    made = os.path.join(state, "start.txt")
    sources = [exe, a.image, a.program] + [os.path.join(saves, f) for f in SAVE_FILES if saves]
    if os.path.exists(made) and os.path.getmtime(made) > max(os.path.getmtime(f) for f in sources if os.path.exists(f)):
        return
    if os.path.exists(state) and not os.path.exists(os.path.join(state, IMPORTS)):
        raise SystemExit("%s is there and was not made by this script" % state)
    if not os.path.exists(os.path.join(saves, SAVE_FILES[0])):  # without them PES's start waits in its first-run menus
        said = ("PES 2021's saves were not found (%s in %s). Set PES_SAVES to the save folder of your PES, the one that holds "
                "that file: docs/install.md, \"Starting a match\"." % (SAVE_FILES[0], saves or os.path.join(documents(), SAVES)))
        with open(state + ".log", "w") as log:
            log.write(said + "\n")
        raise SystemExit(said)
    blank, new = state + ".blank", state + ".new"
    for left in (blank, new):
        shutil.rmtree(left, ignore_errors=True)
    lay_down_blank(exe, a.image, blank)
    ways = dict(os.environ, PES_BOOT="1", PES_BOOT_SAVE=new, PES_BOOT_FRAMES=str(FRAMES_MOST), PES_PLAIN=PLAIN_PLACES, PES_FOUND=os.devnull)
    with open(state + ".log", "w") as log:
        subprocess.run([a.program, blank, a.image, a.root], env=ways, stdout=subprocess.DEVNULL, stderr=log, timeout=SECONDS_MOST)
    if not os.path.exists(os.path.join(new, "start.txt")):
        raise SystemExit("PES's start did not reach its menu before a match: %s.log says how far it came" % state)
    shutil.move(os.path.join(blank, IMPORTS), new)
    shutil.rmtree(blank)
    shutil.rmtree(state, ignore_errors=True)
    os.rename(new, state)


if __name__ == "__main__":
    main()
