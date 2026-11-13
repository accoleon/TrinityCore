#!/usr/bin/env python3
"""Item 955: per-fight projection accuracy from the `rtrace` Bots.log lines.

Usage: python3 -I analyse.py <bot> <Bots.log> [<Bots.log> ...] [--min-span MS] [--all]
For every fight (a run of `rtrace` samples closed by `rtrace end`) with >= 2 attackers (all with --all):
the measured remaining kill time at each sample = the fight's last `rtrace kill` ms - the sample's ms, and
the ratio projected ttk / measured remaining at every sample whose span >= --min-span (MinSampleMs).
"""
import math
import re
import sys

SAMPLE = re.compile(r"Bot '(\w+)' rtrace ms=(\d+) t=(\d+) dealt=(\d+) taken=(-?\d+) bothp=(\d+) botmax=(\d+) span=(\d+) "
                    r"ttd=(\S+) ttk=(\S+) loss=(\d) power=(\d+) enemies=\[([^\]]*)\]")
END = re.compile(r"Bot '(\w+)' rtrace end ms=(\d+) t=(\d+) .*bothp=(\d+) botmax=(\d+) alive=(\d)")
KILL = re.compile(r"Bot '(\w+)' rtrace kill ms=(\d+) fight_t=(\d+) entry=(\d+) guid=(\d+)")
RETREAT = re.compile(r"Bot '(\w+)'.*(retreat|regroup)", re.I)


def main(argv):
    args = [a for a in argv if not a.startswith("--")]
    bot, files = args[0], args[1:]
    min_span = 3000
    if "--min-span" in argv:
        min_span = int(argv[argv.index("--min-span") + 1])
    show_all = "--all" in argv
    events = []
    for f in files:
        for line in open(f, errors="replace"):
            for kind, rx in (("s", SAMPLE), ("e", END), ("k", KILL)):
                m = rx.search(line)
                if m and m.group(1) == bot:
                    events.append((kind, m))
                    break
            else:
                if "rtrace" not in line and RETREAT.search(line) and f"'{bot}'" in line:
                    events.append(("r", line.strip()))
    fights, cur, kills, retreats = [], [], [], []
    for kind, m in events:
        if kind == "s":
            cur.append(m)
        elif kind == "k":
            kills.append(int(m.group(2)))
        elif kind == "r":
            retreats.append(m)
        elif kind == "e" and cur:
            fights.append((cur, int(m.group(2)), int(m.group(6)), int(m.group(4)), int(m.group(5)), list(retreats)))
            cur, retreats = [], []
    n = 0
    print("fight\tattackers\tdur_s\tlast_kill_t\tend_hp%\talive\tretreat_lines\tworst_ratio\tpoints")
    rows = []
    for samples, end_ms, alive, endhp, endmax, rlines in fights:
        start = int(samples[0].group(2))
        guids = set()
        for s in samples:
            for e in s.group(13).split(","):
                if e:
                    guids.add(e.split(":")[0])
        fk = [k for k in kills if start - 1000 <= k <= end_ms]
        if len(guids) < 2 and not show_all:
            continue
        n += 1
        last = max(fk) if fk else None
        pts = []
        for s in samples:
            ms, span, ttk = int(s.group(2)), int(s.group(8)), float(s.group(10))
            if span < min_span or last is None or last <= ms or math.isinf(ttk):
                continue
            rem = (last - ms) / 1000.0
            pts.append((int(s.group(3)) / 1000.0, ttk, rem, ttk / rem, float(s.group(9)), s.group(11)))
        worst = max(pts, key=lambda p: abs(math.log(p[3])))[3] if pts else float("nan")
        print(f"{n}\t{len(guids)}\t{(end_ms - start) / 1000:.1f}\t{(last - start) / 1000 if last else -1:.1f}\t"
              f"{100 * endhp / endmax:.0f}\t{alive}\t{len(rlines)}\t{worst:.2f}\t{len(pts)}")
        rows.append((n, pts, rlines))
    print()
    print("fight\tt_s\tprojected_ttk\tmeasured_remaining\tratio\tttd\tloss")
    for n, pts, _ in rows:
        for t, ttk, rem, r, ttd, loss in pts:
            print(f"{n}\t{t:.1f}\t{ttk:.1f}\t{rem:.1f}\t{r:.2f}\t{ttd:.1f}\t{loss}")
    for n, _, rl in rows:
        for line in rl:
            print(f"retreat line fight {n}: {line}")


if __name__ == "__main__":
    main(sys.argv[1:])
