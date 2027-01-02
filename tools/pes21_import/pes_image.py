"""PES 2021's program as it lies in memory (file offset = address - 0x140000000), read from PES2021.exe as it is on disk: its headers and sections,
as they are. src/pes/exe.hpp (OpenInMemory) reads it by the same rule."""
import bisect
import mmap
import struct

IMAGE_BASE = 0x140000000
SECTION_BYTES = 40
PAGE = 0x1000


class Image:
    """A read-only binary file over the program as in memory, `size` bytes long. A file that is no PE image reads as it is."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self._file = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        self.size, self._at = len(self._file), 0
        self._parts = [(0, 0, self.size)]  # (place in memory, place in the file, bytes), in memory's order
        self.sections = []  # (name, address - IMAGE_BASE, bytes in memory)
        head = self._file[:0x1000]
        pe = struct.unpack_from("<I", head, 0x3C)[0] if head[:2] == b"MZ" and len(head) >= 0x40 else 0
        if not pe or head[pe:pe + 4] != b"PE\0\0":
            return
        count, optional = struct.unpack_from("<H", head, pe + 6)[0], struct.unpack_from("<H", head, pe + 20)[0]
        self.optional = pe + 24  # where the optional header begins
        in_memory, headers = struct.unpack_from("<II", head, self.optional + 56)
        held = []
        for i in range(count):
            at = self.optional + optional + SECTION_BYTES * i
            room, start, raw_size, raw = struct.unpack_from("<4I", self._file, at + 8)
            self.sections.append((self._file[at:at + 8].rstrip(b"\0"), start, room))
            # Windows maps whole pages: the file may hold something between a section's end and its last page's (the 4chan Cup's own functions).
            held.append((start, raw, min(room + PAGE - 1 & ~(PAGE - 1), raw_size)))
        if self.size >= in_memory:  # the tests' small programs lie in their files as in memory
            return
        self.size = in_memory
        self._parts = [(0, 0, headers)] + sorted(held)
        self._starts = [start for start, _, _ in self._parts]

    def pread(self, count, offset):
        count = max(0, min(count, self.size - offset))
        if len(self._parts) == 1:
            return self._file[offset:offset + count]
        i = bisect.bisect_right(self._starts, offset) - 1
        start, raw, held = self._parts[i]
        if offset + count <= start + held:  # one section holds it all
            return self._file[raw + offset - start:raw + offset - start + count]
        out = bytearray(count)
        while i < len(self._parts) and self._parts[i][0] < offset + count:
            start, raw, held = self._parts[i]
            begin, end = max(offset, start), min(offset + count, start + held)
            if begin < end:
                out[begin - offset:end - offset] = self._file[raw + begin - start:raw + end - start]
            i += 1
        return bytes(out)

    def read(self, count=-1):
        data = self.pread(self.size - self._at if count < 0 else count, self._at)
        self._at += len(data)
        return data

    def seek(self, offset, whence=0):
        self._at = offset + (0, self._at, self.size)[whence]
        return self._at

    def close(self):
        self._file.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()
