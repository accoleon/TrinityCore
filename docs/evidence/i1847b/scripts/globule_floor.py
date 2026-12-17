"""Caustic Globules formed below the platform (z < 460: the venom's bed) and how many of the untouched ruptures they are, per Server.log."""
import re, sys
for f in sys.argv[1:]:
    formed = {}; low = tot = unt = untlow = 0
    for l in open(f, errors="replace"):
        m = re.search(r"i(\d+)\] .*42396 Caustic Globule #(\d+) formed at \(([-0-9.]+), ([-0-9.]+), ([-0-9.]+)\)", l)
        if m:
            z = float(m.group(5)); formed[(m.group(1), m.group(2))] = z; tot += 1; low += z < 460
        m = re.search(r"i(\d+)\] .*rupture: globule #(\d+) .*untouched", l)
        if m:
            unt += 1; untlow += formed.get((m.group(1), m.group(2)), 999) < 460
    print(f.split('/')[-1], "formed", tot, "below-floor", low, "untouched", unt, "of which below-floor", untlow)
