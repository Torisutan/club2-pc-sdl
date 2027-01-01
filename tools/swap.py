"""Which drafts are wrong? Puts our version of a function into the retail program and compares the lines with retail's own.

    python -I tools/swap.py SCENARIO FRAMES [PART OF A PATH OR NAME, OR ADDRESS ..] [--group=12] [--jobs=6]

Every function of the source that has another code than the retail program is a draft. Those that fit are tried
in groups; a group that changes the lines is split until the guilty ones are alone. Needs build/retail (tools/retail.py), build/vc7 (tools/vc7.py) and retail's lines in build/reference (regress.py --save).
Our code is linked here, to retail's functions and data: a draft calls what the retail program calls.
"""
import concurrent.futures, pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import regress, retail, vc7
from retail import DIR32, REL32, SRC, read_object
from vc7 import ROOT, CFG, sections

AT = 0x60000000  # where hook.dll puts the code


class Program:
    def __init__(self):
        data = pathlib.Path(CFG["exe"]).read_bytes()
        _, at = sections(data)
        self.image = lambda address, size: data[at(address - 0x400000):][:size]
        self.objects, self.defined, self.votes, self.drafts = {}, {}, {}, {}
        for path in sorted(SRC.rglob("*.c*")):
            obj = (vc7.OUT / path.relative_to(SRC)).with_suffix(".obj")
            if path.suffix in (".c", ".cpp") and obj.exists():
                self.read(path, obj)

    def key(self, path, symbol):
        name, _, _, storage = symbol
        return name if storage == 2 else (path, name)

    def read(self, path, obj):
        symbols, parts = self.objects[path] = read_object(obj)
        for symbol in symbols.values():
            if symbol[2] > 0:
                self.defined.setdefault(self.key(path, symbol), (path, symbol))
        for name, address in re.findall(r"^[^\n/(]*?([\w:]+)(?:\[[^;=\n]*)?(?: = [^;\n]*)?;[ \t]*// 0x([0-9A-F]{8})", path.read_text("latin-1"), re.M):
            begin = "?" + "@".join(reversed(name.split("::"))) + "@@"
            for symbol in symbols.values():
                if symbol[2] > 0 and (symbol[0].startswith(begin) or symbol[0] == "_" + name):
                    self.vote(self.key(path, symbol), int(address, 16))
        tagged = {}
        for address, begin in retail.tags(path):
            tagged.setdefault(begin, []).append(address)
        for begin, addresses in tagged.items():
            ours = [s for s in symbols.values() if s[2] > 0 and not s[1] and s[3] == 2 and s[0].startswith(begin)]
            left = []
            for symbol in ours:
                code, relocations = parts[symbol[2] - 1]
                match = next((a for a in addresses if self.equal(a, code, relocations)), None)
                if match is None:
                    left.append(symbol)
                    continue
                self.vote(symbol[0], match)
                found = self.image(match, len(code))
                for at, index, kind in relocations:
                    there, here = struct.unpack_from("<I", found, at)[0], struct.unpack_from("<I", code, at)[0]
                    if kind in (DIR32, REL32):
                        self.vote(self.key(path, symbols[index]), (there - here + (match + at + 4 if kind == REL32 else 0)) & 0xFFFFFFFF)
                addresses = [a for a in addresses if a != match]
            if len(left) == len(addresses) == 1:  # overloads that are both drafts are not told apart
                self.drafts[addresses[0]] = path, left[0]
                self.vote(left[0][0], addresses[0])

    def equal(self, address, code, relocations):
        found, masked = self.image(address, len(code)), bytearray(code)
        for at, _, _ in relocations:
            masked[at:at + 4] = found[at:at + 4]
        return masked == found

    def vote(self, key, address):
        votes = self.votes.setdefault(key, {})
        votes[address] = votes.get(address, 0) + 1

    def address(self, key):
        votes = self.votes.get(key)
        return max(votes, key=votes.get) if votes else None

    def link(self, drafts):
        """Our code for these drafts, for AT, and what the program does not have by an address of ours."""
        image, placed, work, own = bytearray(), {}, [], set()

        def place(path, section):
            if (path, section) not in placed:
                code, relocations = self.objects[path][1][section - 1]
                image.extend(bytes(-len(image) % 16))
                placed[path, section] = len(image)
                image.extend(code)
                work.append((path, section, relocations))
            return AT + placed[path, section]

        table = [(address, place(self.drafts[address][0], self.drafts[address][1][2])) for address in drafts]
        while work:
            path, section, relocations = work.pop()
            symbols = self.objects[path][0]
            for at, index, kind in relocations:
                symbol = symbols[index]
                key = self.key(path, symbol)
                target = self.address(key)
                if symbol[3] != 2 and symbol[2] == section:  # inside of the function, a table of a switch
                    target = place(path, section) + symbol[1]
                if target is None:
                    if key not in self.defined:
                        raise LookupError(f"{symbol[0]}: no address")
                    home, symbol = self.defined[key]
                    target = place(home, symbol[2]) + symbol[1]
                    own.add(symbol[0])
                here = placed[path, section] + at
                value = struct.unpack_from("<I", image, here)[0] + target - (AT + here + 4 if kind == REL32 else 0)
                struct.pack_into("<I", image, here, value & 0xFFFFFFFF)
        return struct.pack("<II", len(table), len(image)) + b"".join(struct.pack("<II", *t) for t in table) + image, own


def main():
    words = [a for a in sys.argv[1:] if not a.startswith("--")]
    options = dict((a[2:].split("=", 1) + [""])[:2] for a in sys.argv[1:] if a.startswith("--"))
    scenario, frames, parts = words[0], int(words[1]), words[2:]
    program = Program()
    label = lambda a: f"{a:08X} {program.drafts[a][0].name} {program.drafts[a][1][0].split('@@')[0]}"
    chosen = [a for a in sorted(program.drafts) if not parts or any(p in f"{program.drafts[a][0].as_posix()} {label(a)}" for p in parts)]
    reference = (ROOT / f"build/reference/{scenario}.txt").read_text().splitlines()[:frames]

    def test(drafts):
        try:
            code, own = program.link(drafts)
        except LookupError as error:
            return f"NOT TESTED, {error}"
        file = ROOT / f"build/swap/{drafts[0]:08X}.bin"
        file.write_bytes(code)
        folder, _, process = regress.start(ROOT / "build/retail/mc2.exe", scenario, f"{drafts[0]:08X}", "", frames, {"MC2_REGRESS_SWAP": str(file)})
        code = process.wait()
        lines = (folder / "lines.txt").read_text().splitlines()
        text = regress.difference(lines, reference) if not code else f"ended with {code} after {len(lines)} frames"
        return ("DIFFERS, " + text if text else "equal") + (f"  [own: {', '.join(sorted(own))[:200]}]" if text and own else "")

    (ROOT / "build/swap").mkdir(exist_ok=True)
    size, wrong = int(options.get("group", 12)), 0
    with concurrent.futures.ThreadPoolExecutor(int(options.get("jobs", 6))) as pool:
        waiting = {pool.submit(test, group): group for group in (chosen[i::-(-len(chosen) // size)] for i in range(-(-len(chosen) // size)))}
        while waiting:
            done, _ = concurrent.futures.wait(waiting, return_when=concurrent.futures.FIRST_COMPLETED)
            for future in done:
                group, text = waiting.pop(future), future.result()
                if text == "equal":
                    continue
                if len(group) == 1:
                    wrong += 1
                    print(f"{label(group[0])}: {text}", flush=True)
                for part in (group[::2], group[1::2]) if len(group) > 1 else ():
                    waiting[pool.submit(test, part)] = part
    print(f"{len(chosen)} of {len(program.drafts)} drafts, {wrong} not equal or not tested")


if __name__ == "__main__":
    main()
