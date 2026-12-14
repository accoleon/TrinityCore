#!/usr/bin/env python3
"""Per role damage, healing and damage taken (k/s) and kill time, per pull and the side's median, against the reference,
read from `telemetry <slice> encounter N --ref FILE` text outputs.

Usage: roles.py <side>=<dir> [<side>=<dir> ...]   (each dir holds encounter-*-ref.txt)
"""
import re
import statistics
import sys
from pathlib import Path


def parse(path):
    text = Path(path).read_text()
    kill = re.search(r"kill time ([\d.]+) s against the reference ([\d.]+) s", text)
    deaths = re.search(r"^encounter \d+: .*?, (kill|wipe)", text, re.M)
    roles = {}
    block = text.split("Per role:")[1].split("\n\n")[0].splitlines()[2:] if "Per role:" in text else []
    for line in block:
        f = line.split()
        if len(f) < 12:
            continue
        roles[f[0]] = dict(dps=float(f[3]), ref_dps=float(f[4]), hps=float(f[6]), ref_hps=float(f[7]),
                           dtps=float(f[9]), ref_dtps=float(f[10]))
    return dict(kill_s=float(kill.group(1)), ref_kill_s=float(kill.group(2)), result=deaths.group(1) if deaths else "?", roles=roles)


def main():
    for arg in sys.argv[1:]:
        side, d = arg.split("=")
        pulls = [(p.name, parse(p)) for p in sorted(Path(d).glob("encounter-*-ref.txt"), key=lambda p: int(p.name.split("-")[1]))]
        print(f"== {side}")
        print(f"{'pull':24} {'kill_s':>7} {'ref':>6}  " + "  ".join(f"{r:>6}_dps {r:>6}_hps {r:>6}_dtps" for r in ("tank", "healer", "dps")))
        for name, p in pulls:
            cells = []
            for r in ("tank", "healer", "dps"):
                x = p["roles"].get(r, {})
                cells.append(f"{x.get('dps', 0):10.1f} {x.get('hps', 0):10.1f} {x.get('dtps', 0):11.1f}")
            print(f"{name:24} {p['kill_s']:7.1f} {p['ref_kill_s']:6.1f}  " + "  ".join(cells))
        ref = pulls[0][1]
        print(f"{'median (ratio to ref)':24} {statistics.median(p['kill_s'] for _, p in pulls):7.1f} {ref['ref_kill_s']:6.1f}  ", end="")
        cells = []
        for r in ("tank", "healer", "dps"):
            vals = []
            for k in ("dps", "hps", "dtps"):
                m = statistics.median(p["roles"][r][k] for _, p in pulls if r in p["roles"])
                rv = ref["roles"][r][f"ref_{k}"]
                vals.append(f"{m:6.1f}({m / rv if rv else float('nan'):4.2f})")
            cells.append(" ".join(vals))
        print("  ".join(cells))
        print(f"{'reference':24} {'':7} {'':6}  " + "  ".join(
            f"{ref['roles'][r]['ref_dps']:10.1f} {ref['roles'][r]['ref_hps']:10.1f} {ref['roles'][r]['ref_dtps']:11.1f}"
            for r in ("tank", "healer", "dps")))
        print()


if __name__ == "__main__":
    main()
