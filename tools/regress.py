"""Play scenarios in a build and compare the state of each frame.

    python -I tools/regress.py EXE [SCENARIO ..] [--runs=2] [--against=DIR] [--shots=300,900] [--save=DIR] [--jobs=6] [--sound] [--joins=EXE]

A scenario is tools/scenarios/NAME.txt: "args:" and "frames:", then the script (src/age/data/regress.h). Without names: all. "sweep"
stands for a drive through each city at each time of day in each weather. Each run has a folder
of its own, build/run/BUILD/NAME.K, with the data of the game from a copy in build/game and without the user's settings. The runs are compared with
each other, and with DIR/NAME.txt; --save keeps the lines there. Pictures: FRAME.bmp in the run's folder.
A scenario with several parts, each begun by a line "peer:", is one network game: an instance for each part, all on this computer. They take
turns, so that the game repeats exactly. Their lines follow each other and begin with PEER/FRAME. --joins: another program for all but the host.
--sound plays in real time and keeps the sound in sound.raw there (44100 Hz, stereo, float), and in clock.txt when each frame was.
No sound device is opened.
"""
import concurrent.futures, json, os, pathlib, re, shutil, socket, subprocess, sys, threading, time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from archive import Archive

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCENARIOS, DATA = ROOT / "tools/scenarios", ROOT / "build/game"
IDLE = {"creationflags": 0x40} if os.name == "nt" else {}  # priority
TIMEOUT, TURN_TIMEOUT = 600, 120  # seconds, for a run and for a turn in a network game
CRUISES = {"losangeles": "lamauro_arcade_cruise", "paris": "paris_arcade_cruise", "tokyo": "tokyoarcade_arcade_cruise"}
SWEEP = {f"sweep_{city}_{time}_{weather}": f"args: -nofe -level={city} -race={race} -tod={time} -weather={weather}\nframes: 600\n60 600 UP\n300 340 LEFT"
         for city, race in CRUISES.items() for time in ("dawn", "midnight", "dusk") for weather in ("clear", "cloudy", "rainy")}


def game_data():
    """Our copy of the data, without programs and videos. Runs link to it, never to the game itself."""
    done = DATA / "complete"
    if done.exists():
        return
    game = pathlib.Path(json.loads((ROOT / "local.json").read_text())["game"])
    shutil.copytree(game, DATA, ignore=shutil.ignore_patterns("*.exe", "video", "userdata"), dirs_exist_ok=True)
    done.touch()


SOUND = {"MC2_REGRESS_CLOCK": "clock.txt", "SDL_AUDIO_DRIVER": "disk", "SDL_AUDIO_DISK_OUTPUT_FILE": "sound.raw"}


def script(name):
    return SWEEP.get(name) or (SCENARIOS / f"{name}.txt").read_text()


def start(exe, name, k, shots, frames=None, more={}, text=None, args="", **pipes):
    lines = (text or script(name)).splitlines()
    setting = lambda key: next(l.split(":", 1)[1].strip() for l in lines if l.startswith(key + ":"))
    frames = frames or int(setting("frames"))
    folder = ROOT / f"build/run/{exe.parent.name}/{name}.{k}"
    if folder.exists():
        shutil.rmtree(folder)
    for path in DATA.rglob("*"):
        target = folder / path.relative_to(DATA)
        if path.is_file() and path.name != "complete":
            target.parent.mkdir(parents=True, exist_ok=True)
            # A DLL that runs cannot be deleted, not even by another of its names.
            shutil.copy(path, target) if path.suffix == ".dll" else os.link(path, target)
    (folder / "userdata").mkdir()
    shutil.copy(exe, folder / exe.name)
    for dll in exe.parent.glob("*.dll"):
        shutil.copy(dll, folder / dll.name)
    race = re.search(r"-level=(\w+) -race=(\w+)", setting("args"))
    if race:
        # Main reads the settings of the race before it opens the archive; without them every race is of type roam.
        info = f"tune/race/{race[1]}/{race[2]}.rinf"
        (folder / info).parent.mkdir(parents=True, exist_ok=True)
        (folder / info).write_bytes(Archive(DATA / "assets_p.dat").read(info))
    (folder / "input.txt").write_text("\n".join(l for l in lines if not l.startswith(("args:", "frames:"))))
    local = json.loads((ROOT / "local.json").read_text())
    # "environment" can choose a graphics card that no desktop depends on: {"SHIM_MCCOMPAT": "0x800000001"} is the NVIDIA one of a laptop.
    env = dict(os.environ, **local.get("environment", {}), MC2_REGRESS_OUT="lines.txt", MC2_REGRESS_INPUT="input.txt", MC2_REGRESS_FRAMES=str(frames),
               MC2_REGRESS_ARGS="-window -novblank -width=640 -height=480 " + ("" if "MC2_REGRESS_CLOCK" in more else "-noaudio ") + setting("args") + args, MC2_REGRESS_SHOTS=shots, **more)
    launcher = local.get("launcher", [])  # ["wine"] on Linux
    with open(folder / "log.txt", "w") as log:
        return folder, frames, subprocess.Popen([*launcher, str(folder / exe.name)], cwd=folder, env=env,
                                                                 **{"stdin": subprocess.DEVNULL, "stdout": log, "stderr": log, **pipes}, **IDLE)




def free_ports():
    """The first of ten ports for a game, and a socket that keeps them ours: it holds the last one."""
    for first in range(20000, 60000, 10):
        last = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            last.bind(("127.0.0.1", first + 9))
            return first, last
        except OSError:
            last.close()


def play_network(exe, joins, name, k, shots, frames, more):
    """As play, for a game of several instances."""
    port, held = free_ports()
    parts = re.split(r"^peer:.*\n", script(name), flags=re.M)[1:]
    peers = [start(joins if i else exe, name, f"{k}.{i}" if joins == exe else f"{k}.{i}.{exe.parent.name}+{joins.parent.name}", shots, frames, dict(more, MC2_REGRESS_TURNS="1"), part, f" -netport={port}", stdin=subprocess.PIPE, stdout=subprocess.PIPE)
             for i, part in enumerate(parts)]
    logs = [open(folder / "log.txt", "ab") for folder, _, _ in peers]
    times = {}

    def run(i):
        """Until the instance has used its turn or ended."""
        for line in peers[i][2].stdout:
            turn = re.search(rb"regress: turn (\d+)\s*$", line)
            if turn:
                times[i], last[0] = int(turn[1]), time.monotonic()
                return
            logs[i].write(line)
        times.pop(i, None)

    last, done = [time.monotonic()], threading.Event()

    def watch():
        """Ends the game when a turn hangs."""
        while not done.wait(5):
            if time.monotonic() - last[0] > TURN_TIMEOUT:
                for _, _, process in peers:
                    process.kill()

    threading.Thread(target=watch, daemon=True).start()
    for i in range(len(peers)):
        run(i)
    while times:
        i = min(times, key=lambda i: (times[i], i))
        try:
            peers[i][2].stdin.write(b"\n")
            peers[i][2].stdin.flush()
        except OSError:
            pass  # it has ended, which run() sees
        run(i)
    done.set()
    held.close()
    wrong, all_lines = [], []
    for i, (folder, frames, process) in enumerate(peers):
        code = process.wait()
        logs[i].close()
        out = folder / "lines.txt"
        lines = out.read_text().splitlines() if out.exists() else []
        if code or len(lines) != frames:
            wrong.append(f"FAILED, peer {i} ended with {code} after {len(lines)} of {frames} frames, see {folder / 'log.txt'}")
        all_lines += [f"{i}/{line}" for line in lines]
    return "; ".join(wrong), all_lines


def play(exe, joins, name, *args):
    """What is wrong with a run, or an empty text, and its lines."""
    if re.search("^peer:", script(name), re.M):
        return play_network(exe, joins, name, *args)
    folder, frames, process = start(exe, name, *args)
    try:
        code = process.wait(TIMEOUT)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()
        code = "timeout"
    out = folder / "lines.txt"
    lines = out.read_text().splitlines() if out.exists() else []
    wrong = code or len(lines) != frames
    return f"FAILED, ended with {code} after {len(lines)} of {frames} frames, see {folder / 'log.txt'}" if wrong else "", lines


def difference(a, b):
    """Where two lists of lines differ first, or an empty text."""
    for x, y in zip(a, b):
        if x != y:
            fields = [f"{p} / {q}" for p, q in zip(x.split()[2:], y.split()[2:]) if p != q]
            return f"frame {x.split()[0]}: {', '.join(fields)}"
    return "" if len(a) == len(b) else f"{len(a)} / {len(b)} frames"


def main():
    options = dict(a[2:].partition("=")[::2] for a in sys.argv[1:] if a.startswith("--"))
    exe, *names = [a for a in sys.argv[1:] if not a.startswith("--")]
    exe, joins = (pathlib.Path(p).resolve() for p in (exe, options.get("joins", exe)))
    names = [n for name in names for n in (SWEEP if name == "sweep" else [name])] or sorted(p.stem for p in SCENARIOS.glob("*.txt"))
    game_data()
    begun = time.time()
    failed, results = False, {}
    with concurrent.futures.ThreadPoolExecutor(int(options.get("jobs", 6))) as pool:
        runs = {(name, k): pool.submit(play, exe, joins, name, k, options.get("shots", ""), None, SOUND if "sound" in options else {}) for name in names for k in range(int(options.get("runs", 2)))}
        for (name, k), run in runs.items():
            wrong, results[name, k] = run.result()
            if wrong:
                failed = True
                print(f"{name}.{k}: {wrong}")
    for name in names:
        lines = results[name, 0]
        others = [(f"run {k}", results[name, k]) for k in range(1, int(options.get("runs", 2)))]
        if "against" in options:
            others.append((options["against"], (pathlib.Path(options["against"]) / f"{name}.txt").read_text().splitlines()))
        for what, other in others:
            text = difference(lines, other)
            failed |= bool(text)
            print(f"{name}: {'DIFFERS from' if text else 'equals'} {what}{': ' + text if text else f', {len(lines)} frames'}")
        if "save" in options and not failed:
            pathlib.Path(options["save"]).mkdir(parents=True, exist_ok=True)
            (pathlib.Path(options["save"]) / f"{name}.txt").write_text("\n".join(lines) + "\n", newline="\n")
    print(f"{'FAILED' if failed else 'passed'}, {time.time() - begun:.0f} s")
    return failed


if __name__ == "__main__":
    sys.exit(main())
