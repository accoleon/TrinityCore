#!/usr/bin/env python3
"""Our Razor Dive picks from Server.log's `Razor Dive at` lines (spell_den_of_nalorakk_razor_dive), per party suffix in
SUFFIXES: victim role share (Kukokarn* healer, Viadok* tank, else damage dealer), how each pick was made, consecutive dives
of one Striker on the same victim, two Strikers' dives within 5 s on the same victim, set beside the retail rule
(ref-dive-rule.txt: healer 27%, damage 71%, tank 1%, same 42%, cross 2%).
Usage: ours_dives.py SERVER_LOG FROM_MS SUFFIX..."""
import collections, re, sys
log, since, sufs = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
rx = re.compile(r"\[(\d+)\] i(\d+) Keen-Eyed Striker (\S+): Razor Dive at (\S+) \(([^,)]+)")
rows = []
for line in open(log, errors="replace"):
    m = rx.search(line)
    if not m:
        continue
    t, inst, s, v, how = int(m[1]), m[2], m[3], m[4], m[5]
    suf = next((x for x in sufs if v.endswith(x)), None)
    if suf is None or t < since:
        continue
    role = "healer" if v.startswith("Kukokarn") else "tank" if v.startswith("Viadok") else "dps"
    rows.append((t, inst, s, v, role, how.split(" (")[0]))
n = len(rows)
roles = collections.Counter(r[4] for r in rows)
print(f"{n} dives over {len({r[1] for r in rows})} instances; victim role: " + ", ".join(f"{k} {v} ({100 * v / n:.0f}%)" for k, v in roles.most_common()))
print("  member share: " + ", ".join(f"{k} {v}" for k, v in collections.Counter(re.sub(r'[a-z]{2}$', '', r[3]) for r in rows).most_common()))
print("  pick: " + ", ".join(f"{k} {v}" for k, v in collections.Counter(r[5] for r in rows).most_common()))
per = collections.defaultdict(list)
for r in rows:
    per[(r[1], r[2])].append(r)
same = diff = 0
for seq in per.values():
    for a, b in zip(seq, seq[1:]):
        same += a[3] == b[3]; diff += a[3] != b[3]
cross = cn = 0
byi = collections.defaultdict(list)
for r in rows:
    byi[r[1]].append(r)
for L in byi.values():
    L.sort()
    for i, a in enumerate(L):
        for b in L[i + 1:]:
            if b[0] - a[0] > 5000:
                break
            if a[2] != b[2]:
                cn += 1; cross += a[3] == b[3]
print(f"  consecutive dives of one Striker on the same victim: {same} of {same + diff}" + (f" ({100 * same / (same + diff):.0f}%)" if same + diff else ""))
print(f"  two Strikers within 5 s on the same victim: {cross} of {cn}" + (f" ({100 * cross / cn:.0f}%)" if cn else ""))
