"""boss_stand.py NAME=Server.log ...: how far The Hoardmonger stands from its spot at Spoiled Supplies, by second after the cast (its script's position lines, party pulls only): share of the readings more than 1 yd away."""
import re, sys, math, collections as C
for a in sys.argv[1:]:
    n, f = a.split('='); pos = {}; s = {}; B = C.defaultdict(list)
    for l in open(f, errors='replace'):
        m = re.search(r'\[(\d+)\] The Hoardmonger \S+ instance (\d+): (?:at \(([-\d.]+), ([-\d.]+)\)|event Spoiled Supplies)', l)
        if not m: continue
        t, i = int(m[1]) / 1000, m[2]
        if m[3]:
            pos[i] = (float(m[3]), float(m[4]))
            if i in s and 0 <= t - s[i][0] < 14: B[int((t - s[i][0]) // 2) * 2].append(math.dist(pos[i], s[i][1]) > 1)
        elif i in pos: s[i] = (t, pos[i])
    print(n, ', '.join(f'{k}-{k + 2} s {sum(v)} of {len(v)}' for k, v in sorted(B.items())))
