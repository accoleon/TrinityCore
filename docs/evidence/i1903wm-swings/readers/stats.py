"""stats.py REPORT_JSON_DIR... : p values of the wave's +21 keys against older sets (Fisher on keys without a death, timed, wiped; permutation on deaths a key), and the deaths in minutes with under 5000 world updates."""
import random, re, sqlite3, sys, json
from math import comb
W = "/home/accoleon/wowmidnight-runtime/i1903wa-work/"
def fisher(a, b, c, d):
    n = a+b+c+d; r = a+b; k = a+c; p = lambda x: comb(r, x)*comb(n-r, k-x)/comb(n, k); q = p(a)
    return sum(p(x) for x in range(max(0, k-n+r), min(r, k)+1) if p(x) <= q*(1+1e-9))
def per_key(s, prefix=None):
    c = sqlite3.connect(f"file:{W}{s}/db.sqlite?mode=ro", uri=True); out = {}
    for i, run, st, lv in c.execute("select id,run_id,started_ms,level from keystone_run"):
        m = c.execute("select guid,name from keystone_member where keystone_run=?", (i,)).fetchall()
        if lv != 21: continue
        g = ",".join(str(x[0]) for x in m)
        out[m[0][1][-2:]] = [(t-st)/1000 for t, in c.execute(f"select t from event_row where run_id=? and feature='death' and type='died' and guid in ({g}) and t between ? and ?", (run, st, st+2000000))]
    return out
wa = per_key("wa")
# clean, timed, wiped of 14 (wave) and of the older set, from the report's totals
T = {"wa": (5, 11, 3, 14), "vn": (8, 14, 0, 14), "vj": (6, 9, 5, 14), "uz": (5, 8, 0, 8)}
random.seed(1)
for s in ("vn", "vj", "uz"):
    o = per_key(s); a, b = [len(v) for v in wa.values()], [len(v) for v in o.values()]
    obs = abs(sum(a)/len(a) - sum(b)/len(b)); pool = a+b; hit = 0; N = 100000
    for _ in range(N):
        random.shuffle(pool); hit += abs(sum(pool[:len(a)])/len(a) - sum(pool[len(a):])/len(b)) >= obs - 1e-9
    x, y = T["wa"], T[s]
    print(f"wa vs {s} (+21, {y[3]} keys): deaths {sum(a)} vs {sum(b)} (a key {sum(a)/len(a):.2f} vs {sum(b)/len(b):.2f}, permutation p {hit/N:.3f}) | "
          + " | ".join(f"{n} {x[i]}/{x[3]} vs {y[i]}/{y[3]} p {fisher(x[i], x[3]-x[i], y[i], y[3]-y[i]):.3f}" for i, n in enumerate(("without a death", "timed", "wiped"))))
slow = []
for l in open("tables/tick.txt"):
    m = re.match(r"minute ending (\d+) .*?: (\d+) updates", l)
    if m and int(m[2]) < 5000: slow.append((int(m[1])-60, int(m[1])))
c = sqlite3.connect(f"file:{W}wa/db.sqlite?mode=ro", uri=True)
inside, outside = [], []
for l, st, run, i in [(None, s, r, i) for i, r, s in c.execute("select id,run_id,started_ms from keystone_run")]:
    m = c.execute("select guid,name from keystone_member where keystone_run=?", (i,)).fetchall()
    for t, g in c.execute(f"select t,guid from event_row where run_id=? and feature='death' and type='died' and guid in ({','.join(str(x[0]) for x in m)})", (run,)):
        (inside if any(a < t/1000 <= b for a, b in slow) else outside).append(f"{m[0][1][-2:]} {(t-st)/1000:.0f}")
print(f"minutes under 5000 updates: {len(slow)} | deaths in them {len(inside)}: {', '.join(inside)} | deaths outside {len(outside)}: {', '.join(outside)}")
