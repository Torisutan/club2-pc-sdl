"""List or read the files in an archive of the game (the optimized form of src/age/zipfile/zipfile.c).

    python -I tools/archive.py ARCHIVE [PART OF A NAME]    names and sizes
    python -I tools/archive.py ARCHIVE --print NAME        one file, to the standard output
"""
import pathlib, struct, sys, zlib

CHARACTERS = "\0 #$()-./?0123456789_abcdefghijklmnopqrstuvwxyz~"
FIRST_PREFIX_CODE = 56


class Archive:
    def __init__(self, path):
        self.file = open(path, "rb")
        magic, count, entries_size, names_size = struct.unpack("<4s3I", self.file.read(16))
        if magic != b"Dave":
            sys.exit(f"{path}: not an optimized archive")
        self.file.seek(2048)
        entries, names = self.file.read(entries_size), self.file.read(names_size)
        self.entries, previous = {}, ""
        for i in range(count):
            name, *place = struct.unpack_from("<4I", entries, 16 * i)
            codes = self.codes(names, name)
            first = next(codes)
            if first >= FIRST_PREFIX_CODE:
                second = next(codes)
                previous = previous[:first - FIRST_PREFIX_CODE | (second & 31) << 3]
            else:
                previous = CHARACTERS[first] if first else ""
            if first:
                for code in codes:
                    if not code:
                        break
                    previous += CHARACTERS[code]
            self.entries[previous] = place

    @staticmethod
    def codes(names, at):
        bit = 8 * at
        while True:
            yield int.from_bytes(names[bit >> 3:(bit >> 3) + 2], "little") >> (bit & 7) & 63
            bit += 6

    def read(self, name):
        offset, size, packed = self.entries[name.lower()]
        self.file.seek(offset)
        data = self.file.read(packed)
        return data if size == packed else zlib.decompress(data, -15)


if __name__ == "__main__":
    archive = Archive(sys.argv[1])
    if sys.argv[2:3] == ["--print"]:
        sys.stdout.buffer.write(archive.read(sys.argv[3]))
    else:
        for name, (_, size, _) in archive.entries.items():
            if "".join(sys.argv[2:]) in name:
                print(size, name)
