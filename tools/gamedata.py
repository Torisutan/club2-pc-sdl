"""Take from the game what the build needs: build/gamedata/dlls.obj, which imports Miles and Bink, and build/gamedata/retail_data.cpp.

    python -I tools/gamedata.py

Needs the paths in local.json. The names of the functions come from the DLLs of the game; the shader programs and the font from the retail program.
"""
import hashlib, json, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "build/gamedata"
CFG = json.loads((ROOT / "local.json").read_text())
EXE_MD5 = "3b1816ce5e468abc138dcfbd88a32fae"
SHADERS = {"FresnelHeadlightsCode": 0x648658, "ProjectedMaskCode": 0x648970, "ProjectedMaskWindowsCode": 0x648A00, "ProjectedMaskCarCode": 0x648A98,
           "ProjectedMaskDetailMapCode": 0x648B18, "UnlitSkinnedCode": 0x675868, "LitSkinnedCode": 0x675950, "LitSkinned3Code": 0x675B30,
           "CubeMapFresnelCode": 0x675DF0, "FresnelCode": 0x676088}
FONT = 0x675050


def sections(data):
    pe = struct.unpack_from("<I", data, 60)[0]
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    found = [struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8) for i in range(count)]
    return pe, lambda rva: next(raw + rva - va for size, va, rawsize, raw in found if va <= rva < va + max(size, rawsize))


def exports(name):
    data = (pathlib.Path(CFG["game"]) / name).read_bytes()
    pe, at = sections(data)
    text = lambda rva: data[at(rva):data.index(b"\0", at(rva))]
    table = at(struct.unpack_from("<I", data, pe + 24 + 96)[0])
    total, names = struct.unpack_from("<I", data, table + 24)[0], at(struct.unpack_from("<I", data, table + 32)[0])
    return [text(n) for n in struct.unpack_from(f"<{total}I", data, names)]


def import_object(dlls):
    """The import tables of the DLLs as an object file, which the linkers of all compilers put together with those of the import libraries."""
    parts = [".idata$2", ".idata$4", ".idata$5", ".idata$6"]  # the DLLs, the names to look up, the addresses found, the text
    directory, lookup, text, symbols = bytearray(), bytearray(), bytearray(), []
    relocations = [[], [], [], []]  # (offset, section it points into); the offset in there stands at the place itself
    for dll in dlls:
        relocations[0] += [(len(directory), 1), (len(directory) + 12, 3), (len(directory) + 16, 2)]
        directory += struct.pack("<5I", len(lookup), 0, 0, len(text), len(lookup))
        text += dll.encode() + b"\0" * (2 - len(dll) % 2)
        for name in exports(dll):
            symbols.append((b"__imp_" + (name if name[:1] == b"_" and b"@" in name else b"_" + name), len(lookup), 3, 2))
            for table in relocations[1:3]:
                table.append((len(lookup), 3))
            lookup += struct.pack("<I", len(text))
            text += b"\0\0" + name + b"\0" * (2 - len(name) % 2)
        lookup += bytes(4)
    symbols = [(part.encode(), 0, i + 1, 3) for i, part in enumerate(parts)] + symbols
    headers, body, start = b"", b"", 20 + 40 * len(parts)
    for part, data, table in zip(parts, (directory, lookup, lookup, text), relocations):
        at = start + len(body)
        headers += struct.pack("<8s6I2HI", part.encode(), 0, 0, len(data), at, at + len(data), 0, len(table), 0, 0xC0300040)
        body += data + b"".join(struct.pack("<2IH", offset, target, 7) for offset, target in table)  # IMAGE_REL_I386_DIR32NB
    strings, table = b"", b""
    for name, value, section, kind in symbols:
        table += struct.pack("<2I", 0, 4 + len(strings)) + struct.pack("<I2H2B", value, section, 0, kind, 0)
        strings += name + b"\0"
    head = struct.pack("<2H3I2H", 0x14C, len(parts), 0, start + len(body), len(symbols), 0, 0)
    return head + headers + body + table + struct.pack("<I", 4 + len(strings)) + strings


def retail_data():
    """A source file with the shader programs and the font of the retail program."""
    data = pathlib.Path(CFG["exe"]).read_bytes()
    if hashlib.md5(data).hexdigest() != EXE_MD5:
        sys.exit(f"{CFG['exe']}: not the expected program (MD5 {EXE_MD5})")
    pe, at = sections(data)
    base = struct.unpack_from("<I", data, pe + 24 + 28)[0]
    text = "extern const unsigned long " + ", ".join(f"{n}[]" for n in SHADERS) + ";\n"
    for name, va in SHADERS.items():
        code, start = [], at(va - base)
        while not code or code[-1] != 0xFFFF:  # the end token
            code.append(struct.unpack_from("<I", data, start + 4 * len(code))[0])
        text += f"const unsigned long {name}[] = {{ {', '.join(f'0x{c:X}' for c in code)} }};\n"
    font = data[at(FONT - base):][:127 * 8]
    rows = ", ".join("{ " + ", ".join(map(str, font[i:i + 8])) + " }" for i in range(0, len(font), 8))
    return text + f"extern const unsigned char FontBits[][8];\nconst unsigned char FontBits[][8] = {{ {rows} }};\n"


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "dlls.obj").write_bytes(import_object(["mss32.dll", "binkw32.dll"]))
    (OUT / "retail_data.cpp").write_text(retail_data())
