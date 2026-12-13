#!/usr/bin/env python3
"""Ours: per spell of the named bots, the damage after Unit::SpellDamageBonusDone (before the target's taken modifiers
and the crit multiplier) divided by the attack power on the same spells.dmgcalc line, beside the retail per-AP medians
(retail-perap.py). The taken multiplier (median of the DmgTaken lines of the spell) is printed, not applied: Warcraft Logs unmitigatedAmount
excludes it (Fire Nova 333977: amount = 3.000 x unmitigatedAmount on every retail hit, our takenMod 3.0)."""
import gzip, re, statistics as st, sys
path, names = sys.argv[1], set(sys.argv[2].split(','))
retail = {60103: 16.87, 188196: 13.86, 195592: 7.17, 458267: 12.87, 455622: 7.37, 467283: 7.23, 458147: 4.16, 3606: 2.88,
          32175: 5.69, 469270: 4.62, 333977: 3.34, 187874: 7.01, 32176: 2.83, 188389: 0.44, 197214: 16.58}
done, taken, aps = {}, {}, []
opener = gzip.open if path.endswith('.gz') else open
for line in opener(path, 'rt'):
    m = re.search(r'DmgDone caster \d+ owner (\S+) spell (\d+) eff (\d+) type (\d+) .* ap (\d+) .* post (\d+)', line)
    if m and m.group(1) in names and m.group(3) == '0':
        s, ap, post = int(m.group(2)), int(m.group(5)), int(m.group(6))
        if ap:
            done.setdefault(s, []).append((post, ap)); aps.append(ap)
        continue
    m = re.search(r'DmgTaken victim \d+ spell (\d+) type \d+ in \d+ takenMod ([\d.]+)', line)
    if m:
        taken.setdefault(int(m.group(1)), []).append(float(m.group(2)))
print(f"attack power on the lines: median {st.median(aps):.0f}, max {max(aps)}, share >= 3500: {100*sum(a >= 3500 for a in aps)/len(aps):.1f}%")
print(f"{'spell':>8} {'n':>5} {'AP med':>7} {'post med':>9} {'taken':>6} {'ours/AP':>8} {'retail/AP':>9} {'ratio':>6}")
for s in retail:
    r = done.get(s)
    if not r:
        continue
    t = st.median(taken.get(s, [1.0]))
    per = st.median(p / a for p, a in r)
    print(f"{s:>8} {len(r):>5} {st.median(a for _, a in r):7.0f} {st.median(p for p, _ in r):9.0f} {t:6.2f} {per:8.2f} {retail[s]:9.2f} {per/retail[s]:6.2f}")
