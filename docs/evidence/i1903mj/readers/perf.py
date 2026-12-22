"""perf.py PERF.txt [FROM TO]: the lines of `.bots perf` saved as `<epoch s> BOTPERF <name> k=v ...`, per name: windows, worst max, median p99, share of a core."""
import sys, re, collections, statistics as st
lo, hi = (float(sys.argv[2]), float(sys.argv[3])) if len(sys.argv) > 3 else (0, 9e12)
want = ('world_tick', 'hazard_avoid', 'floor_round', 'escape_spot')
rows = collections.defaultdict(list)
for line in open(sys.argv[1]):
    m = re.match(r'(\d+) BOTPERF (\S+) (.*)', line)
    if m and m[2] in want and lo <= int(m[1]) <= hi:
        rows[m[2]].append(dict(kv.split('=') for kv in m[3].split()))
print('name | windows | calls | acted | worst ms | median p99 ms | core % median, worst')
for n in want:
    r = rows[n]
    if r:
        f = lambda k: [float(x[k]) for x in r]
        print(f"{n} | {len(r)} | {sum(f('calls')):.0f} | {sum(f('acted')):.0f} | {max(f('max_us'))/1000:.1f} | {st.median(f('p99_us'))/1000:.1f} | {st.median(f('core_pct')):.1f}, {max(f('core_pct')):.1f}")
