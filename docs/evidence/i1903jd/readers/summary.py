"""summary.py WAVE_DIR...: from counts.txt and deaths.txt, the first pull of each party: kills, times, counters, and the first death's largest hit."""
import re, sys, os, collections as C, statistics as S
tot = C.Counter()
for w in sys.argv[1:]:
    seen = set(); rows = {"+20": [], "+24": []}
    for l in open(os.path.join(w, "counts.txt")):
        m = re.match(r"(\w\w) (\+\d+) (\w+) (\d+) s: touches (\d+), Shroud hits (\d+), detonations \[(.*?)\], outside hits (\d+)", l)
        if not m or m[1] in seen: continue
        seen.add(m[1]); rows[m[2]].append((m[1], m[3], int(m[4]), int(m[5]), int(m[6]), len([x for x in m[7].split(",") if x.strip()]), m[7].count("S'"), int(m[8])))
    for k, r in rows.items():
        kt = sorted(x[2] for x in r if x[1] == "kill")
        print(f"{w} {k}: {len(kt)} kills of {len(r)} first pulls, kill times {kt} median {S.median(kt) if kt else '-'}; {sum(x[2] for x in r)} s: touches {sum(x[3] for x in r)}, Shroud hits {sum(x[4] for x in r)}, detonations {sum(x[5] for x in r)} ({sum(x[6] for x in r)} in a storm), outside hits {sum(x[7] for x in r)}")
    done = set(); cur = None; first = C.Counter()
    for l in open(os.path.join(w, "deaths.txt")):
        if l.startswith("=="):
            t = l.split()[1]; cur = t if t not in done and t[0] in "tk" else None; res = l.split()[2]; done.add(t)
        elif cur:
            m = re.search(r"8 s: (.*?) \|", l); hits = [(int(p), n) for n, p in re.findall(r"([A-Z][\w' ]+? (?:\d{6,7}|melee)) x\d+ (\d+)%", m[1])] if m else []
            if hits: first[(max(hits)[1], res)] += 1; tot[max(hits)[1]] += 1
            cur = None
    print("   first death of the +24 first pulls, largest source in its last 8 s:", ", ".join(f"{n} ({r}) {c}" for (n, r), c in first.most_common()))
print("all:", tot.most_common())
