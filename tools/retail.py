"""Make the retail program with the test harness: build/retail/mc2.exe, a copy that imports hook.dll (tools/retail/hook.cpp).

    python -I tools/retail.py

The DLL holds the sources of the harness as they are in the program. What they use of the engine gets its retail address from the objects of the VC7
build (tools/vc7.py first; in a checkout of bfbf74c, the harness needs classes that lie as retail's): where a function of ours has the code of the retail program, its operands there are the addresses of what it names.
"""
import collections, pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import vc7
from vc7 import ROOT, SRC, CFG, sections

OUT = ROOT / "build/retail"
SOURCES = [SRC / "age/data/regress.cpp", SRC / "mcgame/regress.cpp", ROOT / "tools/retail/hook.cpp"]
BASE = 0x50000000  # fixed: calls to the program are relative
DIR32, REL32 = 6, 0x14


def read_object(path):
    """Symbols (name, value, section, storage class) and sections (bytes, relocations)."""
    d = path.read_bytes()
    count, _, table, total = struct.unpack_from("<HIII", d, 2)
    strings = table + 18 * total
    symbols, i = {}, 0
    while i < total:
        raw, value, section, kind, storage, more = struct.unpack_from("<8sIhHBB", d, table + 18 * i)
        if raw[:4] == b"\0" * 4:
            at = strings + struct.unpack_from("<I", raw, 4)[0]
            raw = d[at:d.index(b"\0", at)]
        symbols[i] = raw.rstrip(b"\0").decode("latin-1"), value, section, storage
        i += 1 + more
    parts = []
    for s in range(count):
        size, raw, relocations, _, number = struct.unpack_from("<IIIIH", d, 20 + 40 * s + 16)
        parts.append((d[raw:raw + size], [struct.unpack_from("<IIH", d, relocations + 10 * r) for r in range(number)]))
    return symbols, parts


def tags(path):
    """The names that stand under an address, as the compiler begins to write them."""
    text = path.read_text("latin-1")
    for m in re.finditer(r"^// 0x([0-9A-Fa-f]{8})\n([^\n]*?)((?:\w+::)*~?\w+)\(", text, re.M):
        *outer, name = m[3].split("::")
        scope = "".join(f"{o}@" for o in reversed(outer)) + "@"
        if outer and name == outer[-1]:
            yield int(m[1], 16), f"??0{scope}"
        elif name[0] == "~":
            yield int(m[1], 16), f"??1{scope}"
        else:
            yield int(m[1], 16), f"?{name}@{scope}"


def addresses(image):
    """Retail address of each external name that a function with the retail code uses, and of these functions."""
    found = collections.defaultdict(collections.Counter)
    for path in SRC.rglob("*.c*"):
        obj = (vc7.OUT / path.relative_to(SRC)).with_suffix(".obj")
        if path.suffix not in (".c", ".cpp") or not obj.exists():
            continue
        symbols, parts = read_object(obj)
        for address, begin in tags(path):
            for name, value, section, storage in symbols.values():
                if section <= 0 or value or not name.startswith(begin):
                    continue
                code, relocations = parts[section - 1]
                retail, masked = image(address, len(code)), bytearray(code)
                for at, _, _ in relocations:
                    masked[at:at + 4] = retail[at:at + 4]
                if masked != retail:
                    continue
                found[name][address] += 1
                for at, symbol, kind in relocations:
                    target, offset, _, storage = symbols[symbol]
                    there, here = struct.unpack_from("<I", retail, at)[0], struct.unpack_from("<I", code, at)[0]
                    if storage == 2 and kind in (DIR32, REL32):
                        found[target][(there - here + (address + at + 4 if kind == REL32 else 0)) & 0xFFFFFFFF] += 1
    return found


def absolute_object(path, names):
    """An object that gives names their addresses."""
    strings, table = b"", b""
    for name, address in sorted(names.items()):
        table += struct.pack("<IIIhHBB", 0, 4 + len(strings), address, -1, 0, 2, 0)
        strings += name.encode() + b"\0"
    path.write_bytes(struct.pack("<HHIIIHH", 0x14C, 0, 0, 20, len(names), 0, 0) + table + struct.pack("<I", 4 + len(strings)) + strings)


def add_import(data, dll, export):
    """The program with one more section: its list of imports with one more entry."""
    data = bytearray(data)
    pe, at = sections(data)
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], pe + 24
    last = optional + struct.unpack_from("<H", data, pe + 20)[0] + 40 * (count - 1)
    size, va = struct.unpack_from("<II", data, last + 8)
    rva, raw = (va + size + 0xFFF) & ~0xFFF, (len(data) + 0xFFF) & ~0xFFF
    imports, length = struct.unpack_from("<II", data, optional + 104)
    old = data[at(imports):][:length - 20]
    names = len(old) + 40
    thunk = names + 16
    body = old + struct.pack("<5I", rva + thunk, 0, 0, rva + names, rva + thunk + 8) + bytes(20) + dll.encode().ljust(16, b"\0")
    body += struct.pack("<4I", rva + thunk + 16, 0, rva + thunk + 16, 0) + b"\0\0" + export.encode() + b"\0"
    body = body.ljust(0x1000, b"\0")
    data[last + 40:last + 80] = struct.pack("<8s6IHHI", b".hook", len(body), rva, len(body), raw, 0, 0, 0, 0, 0xC0000040)
    struct.pack_into("<H", data, pe + 6, count + 1)
    struct.pack_into("<I", data, optional + 56, rva + len(body))
    struct.pack_into("<II", data, optional + 104, rva, len(old) + 40)
    return data.ljust(raw, b"\0") + body


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    data = pathlib.Path(CFG["exe"]).read_bytes()
    if vc7.hashlib.md5(data).hexdigest() != vc7.EXE_MD5:
        sys.exit(f"{CFG['exe']}: not the expected program (MD5 {vc7.EXE_MD5})")
    _, at = sections(data)
    image = lambda address, size: data[at(address - 0x400000):][:size]
    defined, used, called, objects = set(), set(), set(), []
    for path in SOURCES:
        obj = OUT / f"{path.parent.name}_{path.stem}.obj"
        code, text = vc7.run("cl.exe", *vc7.FLAGS, "/TP", f"/Fo{obj}", path, cwd=OUT)
        if code:
            sys.exit(text)
        objects.append(obj)
        symbols, parts = read_object(obj)
        for name, value, section, storage in symbols.values():
            if storage == 2:
                (defined if section or value else used).add(name)
        called |= {symbols[s][0] for _, relocations in parts for _, s, kind in relocations if kind == REL32}
    found, known = addresses(image), {}
    # hook.cpp sees private members as public ones, which changes one character of their names
    public = {re.sub(r"(@@)[01]", r"\g<1>2", n, count=1): n for n in found}
    for name in used - defined:
        if name[0] != "?":
            continue  # the DLL has its own C library
        values = found.get(name) or found.get(public.get(name))
        if values:
            # operands do not count as code, so an overload can pass for another
            (address, votes), = values.most_common(1)
            if votes < 0.95 * sum(values.values()):
                sys.exit(f"{name}: several addresses, {[(hex(v), n) for v, n in values.items()]}")
            # the linker takes the target of a call as an offset in the DLL
            known[name] = (address - BASE) & 0xFFFFFFFF if name in called else address
    absolute_object(OUT / "retail.obj", known)
    code, text = vc7.run("link.exe", "/nologo", "/dll", "/fixed", f"/base:{BASE:#x}", "/incremental:no", "/map:hook.map", "/export:RegressEndFrame=?RegressEndFrame@@YAXXZ",
                         "/out:hook.dll", *objects, "retail.obj", "kernel32.lib", "user32.lib", "wsock32.lib", cwd=OUT)
    if code:
        sys.exit(text)
    (OUT / "mc2.exe").write_bytes(add_import(data, "hook.dll", "RegressEndFrame"))
    print(f"made {OUT / 'mc2.exe'}, {len(known)} names of the program")


if __name__ == "__main__":
    main()
