#!/usr/bin/env python3
"""Every map's frame rate under each set, from a sweep of tools/profile-maps.sh.

    maps-report.py <sweep folder>

The sweep's folder (dx.sh profile portmaster maps-report fetches its logs)
has send/sets.txt (the sets in order), send/sets/<set>/changes.txt and
logs/<map>.<set>.log, profile-map.sh's log of each run with the frame-time
hooks' perf: lines, a window of 60 frames each. A run's frames per second
are over its windows past the first two (SKIP): the map's first frames, and
the first turn of the player on the spot, its textures' uploads and
lightmaps' first builds in them; "slowest" is its slowest such window's, a
stretch of 60 frames; "worst" its longest frame. A run whose CPU
clock fell below the clock it was set to (a hot device) is marked *.

Markdown on stdout: each set's summary, then a table of every map.
"""
import pathlib
import re
import statistics
import sys

PERF = re.compile(r"^perf: ([\d.]+) fps \| frame ([\d.]+) \(worst ([\d.]+)\)")
CPU_SET = re.compile(r"^cpu: .*max=(\d+)")
CPU_NOW = re.compile(r"^t=\d+ cpu: (\d+)")
SKIP = 2


def read_run(path):
    run = {"windows": [], "set_khz": None, "min_khz": None, "settings": "", "temp": None}
    for line in path.read_text(errors="replace").splitlines():
        m = PERF.match(line)
        if m:
            run["windows"].append((float(m.group(1)), float(m.group(2)), float(m.group(3))))
            continue
        m = CPU_SET.match(line)
        if m:
            run["set_khz"] = int(m.group(1))
            continue
        m = CPU_NOW.match(line)
        if m:
            k = int(m.group(1))
            run["min_khz"] = k if run["min_khz"] is None else min(run["min_khz"], k)
            continue
        if line.startswith("settings:"):
            run["settings"] = line[len("settings:"):].strip()
        elif line.startswith("set:"):
            t = re.search(r"temp: (\d+)", line)
            run["temp"] = int(t.group(1)) / 1000 if t else None
    w = run["windows"][SKIP:]
    if w:
        mean_ms = statistics.mean(x[1] for x in w)
        run["fps"] = 1000.0 / mean_ms
        run["slowest"] = min(x[0] for x in w)
        run["worst"] = max(x[2] for x in w)
    else:
        run["fps"] = None
    run["hot"] = bool(run["set_khz"] and run["min_khz"] and run["min_khz"] < run["set_khz"])
    return run


def main(argv):
    if len(argv) != 1:
        sys.exit(__doc__)
    root = pathlib.Path(argv[0])
    sets = [s for s in (root / "send" / "sets.txt").read_text().split() if s]
    runs = {}
    maps = []
    for log in sorted((root / "logs").glob("*.log")):
        name = log.name[: -len(".log")]
        m, _, s = name.rpartition(".")
        if s not in sets:
            continue
        if m not in maps:
            maps.append(m)
        runs[(m, s)] = read_run(log)

    out = ["# Every map under each set", ""]
    out.append("%d maps, %d runs. Frames per second over each run's windows of 60 frames past the first two; "
               "a set's slowest map is the one with the fewest. * a run whose CPU clock fell below its "
               "setting." % (len(maps), len(runs)))
    out.append("")
    out.append("| Set | Maps | Median fps | Mean fps | Slowest map | Maps at 30+ | 25+ | 20+ | Under 20 | No frames | Hot |")
    out.append("|---|---|---|---|---|---|---|---|---|---|---|")
    for s in sets:
        got = [(m, runs[(m, s)]) for m in maps if (m, s) in runs]
        fps = [(r["fps"], m) for m, r in got if r["fps"] is not None]
        if not fps:
            out.append("| %s | %d | - | - | - | - | - | - | - | %d | - |" % (s, len(got), len(got)))
            continue
        vals = [f for f, _ in fps]
        slow = min(fps)
        out.append("| %s | %d | %.1f | %.1f | %s %.1f | %d | %d | %d | %d | %d | %d |" % (
            s, len(got), statistics.median(vals), statistics.mean(vals), slow[1], slow[0],
            sum(f >= 30 for f in vals), sum(f >= 25 for f in vals), sum(f >= 20 for f in vals),
            sum(f < 20 for f in vals), len(got) - len(fps), sum(r["hot"] for _, r in got)))
    out.append("")
    out.append("## The sets")
    out.append("")
    for s in sets:
        ch = root / "send" / "sets" / s / "changes.txt"
        changes = [c for c in (ch.read_text().splitlines() if ch.exists() else []) if c]
        real = [c for c in changes if not re.search(r": (.*) -> \1$", c)]
        settings = next((runs[(m, s)]["settings"] for m in maps if (m, s) in runs and runs[(m, s)]["settings"]), "")
        out.append("- **%s**: %s. The runs' settings: `%s`" % (s, "; ".join(real) or changes[0] if changes else "-",
                                                                  settings or "-"))
    out.append("")
    out.append("## Every map")
    out.append("")
    out.append("Each cell: frames per second (the slowest window's).")
    out.append("")
    out.append("| Map | " + " | ".join(sets) + " |")
    out.append("|---|" + "---|" * len(sets))
    for m in maps:
        cells = []
        for s in sets:
            r = runs.get((m, s))
            if r is None:
                cells.append("")
            elif r["fps"] is None:
                cells.append("no frames")
            else:
                cells.append("%.1f (%.1f)%s" % (r["fps"], r["slowest"], " *" if r["hot"] else ""))
        out.append("| %s | %s |" % (m, " | ".join(cells)))
    print("\n".join(out))


if __name__ == "__main__":
    main(sys.argv[1:])
