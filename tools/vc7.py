"""Build the program with the original compiler, Visual C++ 7.0: build/vc7/mc2.exe and its map.

    python -I tools/vc7.py

It is compared with the retail program (tools/regress.py). Needs the paths in local.json. The import libraries of Miles and Bink are made from
the names in the DLLs of the game; the shader programs and the font are read from the retail program. What is made of them stays in build/.
"""
import concurrent.futures, functools, hashlib, json, os, pathlib, re, struct, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC, OUT = ROOT / "src", ROOT / "build/vc7"
CFG = json.loads((ROOT / "local.json").read_text())
VC, DX = pathlib.Path(CFG["vc7"]), pathlib.Path(CFG["dx9sdk"])
EXE_MD5 = "3b1816ce5e468abc138dcfbd88a32fae"
FLAGS = ["/nologo", "/c", "/O2", "/Ob1", "/Gy", "/Zc:forScope", f"/I{SRC}", f"/I{SRC / 'age'}"]
ENV = dict(os.environ, PATH=f"{VC / 'bin'};{os.environ['PATH']}",
           INCLUDE=f"{VC / 'include'};{VC / 'PlatformSDK/Include'};{VC / 'PlatformSDK/Include/prerelease'}",
           LIB=f"{VC / 'lib'};{VC / 'PlatformSDK/lib'};{DX / 'Lib'};{OUT / 'lib'}")
LOW = 0x4000  # below normal priority
LIBS = "libc libcp oldnames mss32 binkw32 d3d9 dinput8 dxguid WSock32 WinMM Kernel32 User32 Gdi32 AdvAPI32 Ole32 Uuid".split()
SHADERS = {"FresnelHeadlightsCode": 0x648658, "ProjectedMaskCode": 0x648970, "ProjectedMaskWindowsCode": 0x648A00, "ProjectedMaskCarCode": 0x648A98,
           "ProjectedMaskDetailMapCode": 0x648B18, "UnlitSkinnedCode": 0x675868, "LitSkinnedCode": 0x675950, "LitSkinned3Code": 0x675B30,
           "CubeMapFresnelCode": 0x675DF0, "FresnelCode": 0x676088}
FONT = 0x675050


def run(tool, *args, cwd=OUT):
    done = subprocess.run([str(VC / "bin" / tool), *map(str, args)], env=ENV, cwd=cwd, capture_output=True, text=True, errors="replace", creationflags=LOW)
    return done.returncode, done.stdout


def sections(data):
    pe = struct.unpack_from("<I", data, 60)[0]
    count, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    found = [struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8) for i in range(count)]
    return pe, lambda rva: next(raw + rva - va for size, va, rawsize, raw in found if va <= rva < va + max(size, rawsize))


def import_library(name):
    lib = OUT / f"lib/{name}.lib"
    if lib.exists():
        return
    lib.parent.mkdir(parents=True, exist_ok=True)
    data = (pathlib.Path(CFG["game"]) / f"{name}.dll").read_bytes()
    pe, at = sections(data)
    table = at(struct.unpack_from("<I", data, pe + 24 + 96)[0])
    total, names = struct.unpack_from("<I", data, table + 24)[0], at(struct.unpack_from("<I", data, table + 32)[0])
    exports = []
    for i in range(total):
        start = at(struct.unpack_from("<I", data, names + 4 * i)[0])
        exports.append(data[start:data.index(b"\0", start)].decode())
    (OUT / f"lib/{name}.def").write_text(f"LIBRARY {name}.dll\nEXPORTS\n" + "\n".join(n[1:] if n[0] == "_" and "@" in n else n for n in exports) + "\n")
    code, text = run("lib.exe", "/nologo", "/machine:ix86", f"/def:lib/{name}.def", f"/out:{lib}")
    if code:
        sys.exit(text)
    # LIB notes the decorated names without their underscore ("no prefix"), but these DLLs export them with it
    data, i = bytearray(lib.read_bytes()), 0
    while (i := data.find(b"\0\0\xff\xff\0\0\x4c\x01", i)) >= 0:
        kind = struct.unpack_from("<H", data, i + 18)[0]
        if kind >> 2 & 7 == 2:
            struct.pack_into("<H", data, i + 18, kind & ~0x1C | 1 << 2)
        i += 20
    lib.write_bytes(data)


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
    path = OUT / "retail_data.cpp"
    path.write_text(text + f"extern const unsigned char FontBits[][8];\nconst unsigned char FontBits[][8] = {{ {rows} }};\n")
    return path


@functools.lru_cache(None)
def includes(path):
    """The files of src/ that a file includes itself."""
    names = re.findall(rb'^\s*#\s*include\s*"([^"]+)"', path.read_bytes(), re.M)
    tries = ([d / n.decode() for d in (path.parent, SRC, SRC / "age")] for n in names)
    return [found for t in tries if (found := next((p for p in t if p.exists()), None))]


def newest(path):
    """When the file or anything that it includes was last changed."""
    seen, todo = set(), [path]
    while todo:
        if (p := todo.pop().resolve()) not in seen:
            seen.add(p)
            todo += includes(p)
    return max(p.stat().st_mtime for p in seen)


def compile_file(path, obj):
    """Error text, empty if it compiled or is current."""
    if obj.exists() and obj.stat().st_mtime > newest(path):
        return ""
    obj.parent.mkdir(parents=True, exist_ok=True)
    code, text = run("cl.exe", *FLAGS, "/TC" if path.parent.name == "zlib" else "/TP", f"/Fo{obj}", path, cwd=path.parent)
    if code:
        obj.unlink(missing_ok=True)
    return text if code else ""


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for name in ("mss32", "binkw32"):
        import_library(name)
    jobs = [(p, (OUT / p.relative_to(SRC)).with_suffix(".obj")) for p in sorted(SRC.rglob("*")) if p.suffix in (".c", ".cpp")]
    jobs.append((retail_data(), OUT / "retail_data.obj"))
    with concurrent.futures.ThreadPoolExecutor(max(1, os.cpu_count() - 2)) as pool:
        errors = [e for e in pool.map(lambda j: compile_file(*j), jobs) if e]
    if errors:
        sys.exit(f"{len(errors)} files do not compile\n" + "\n".join(e[-400:] for e in errors[:5]))
    (OUT / "link.rsp").write_text("\n".join(f'"{o}"' for _, o in jobs) + "\n" + "\n".join(f"{l}.lib" for l in LIBS) + "\n")
    code, text = run("link.exe", "/nologo", "/subsystem:windows", "/incremental:no", "/map:mc2.map", "/out:mc2.exe", "@link.rsp")
    (OUT / "link.txt").write_text(text)
    print(text[:2000] if code else f"linked {OUT / 'mc2.exe'}, {len(jobs)} files")
    return code


if __name__ == "__main__":
    sys.exit(main())
