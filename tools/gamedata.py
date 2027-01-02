"""Take from the game what the build needs: build/gamedata/retail_data.cpp with the font.

    python -I tools/gamedata.py

Needs the paths in local.json. The font comes from the retail program.
"""
import hashlib, json, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "build/gamedata"
CFG = json.loads((ROOT / "local.json").read_text())
EXE_MD5 = "3b1816ce5e468abc138dcfbd88a32fae"
FONT = 0x675050


def sections(data):
    pe = struct.unpack_from("<I", data, 60)[0]
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    found = [struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8) for i in range(count)]
    return pe, lambda rva: next(raw + rva - va for size, va, rawsize, raw in found if va <= rva < va + max(size, rawsize))


def retail_data():
    """A source file with the font of the retail program."""
    data = pathlib.Path(CFG["exe"]).read_bytes()
    if hashlib.md5(data).hexdigest() != EXE_MD5:
        sys.exit(f"{CFG['exe']}: not the expected program (MD5 {EXE_MD5})")
    pe, at = sections(data)
    base = struct.unpack_from("<I", data, pe + 24 + 28)[0]
    font = data[at(FONT - base):][:127 * 8]
    rows = ", ".join("{ " + ", ".join(map(str, font[i:i + 8])) + " }" for i in range(0, len(font), 8))
    return f"extern const unsigned char FontBits[][8];\nconst unsigned char FontBits[][8] = {{ {rows} }};\n"


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "retail_data.cpp").write_text(retail_data())
