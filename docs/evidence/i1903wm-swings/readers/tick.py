"""tick.py ARCHIVE WAVE_DIR: the world update diff sampled from the first key's first second (tick.txt) and the world updates of each minute (perf.txt `world_tick` calls)."""
import re, sys, time, statistics
from common import *
W = sys.argv[2]
t0 = min(v[3] for v in KEYS.values()) / 1000; t1 = max(c.execute("select max(ended_ms) from keystone_run").fetchone()[0] / 1000, t0)
d = sorted(int(l.split()[1]) for l in open(W + "/tick.txt") if t0 <= int(l.split()[0]) <= t1)
print(f"first key at {t0:.0f}, last at {t1:.0f} | {len(d)} samples | diff median {statistics.median(d):.0f} ms, p95 {d[int(.95 * (len(d) - 1))]} ms, max {d[-1]} ms")
for l in open(W + "/perf.txt"):
    m = re.match(r"(\d+) BOTPERF world_tick .*?calls=(\d+).*?max_us=(\d+)", l)
    if m and t0 - 60 <= int(m[1]) <= t1 + 60:
        print(f"minute ending {m[1]} (key second {int(m[1]) - t0:.0f}): {m[2]} updates, longest {int(m[3]) / 1000:.0f} ms")
