"""times.py NAME=ARCHIVE...: per archive the medians of The Hoardmonger's start and kill, pool uses broken at 11000498/11000458, deaths; the first beside each other one: Mann-Whitney U for the times, Fisher's exact test for the counts (both two-sided)"""
import sys, subprocess, json, os, math, itertools
from statistics import median, NormalDist
def one(path):
    code = "from common import *\nimport json\nout=[]\nfor k,(l,run,inst,s,e) in KEYS.items():\n b=boss_at(k)\n kill=c.execute(\"select min(ended_ms) from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and result='kill'\",(run,inst)).fetchone()[0]\n kill=kill or min((t for t,_,p in rows(k,'pull','kill') if p.get('entry')==241812),default=None)\n m=[sec(k,t) for t,_,p in rows(k,'gate','use_end') if p.get('result')=='missed' and p.get('use_entry') in (245638,245698)]\n u=len([1 for t,_,p in rows(k,'gate','use_end') if p.get('use_entry') in (245638,245698)])\n d=[sec(k,t) for t,_,p in rows(k,'death','died')]\n out.append((l,b and sec(k,b),kill and sec(k,kill),m,u,d))\nprint(json.dumps(out))"
    return json.loads(subprocess.run([sys.executable, "-c", code, path], capture_output=True, text=True, cwd=os.path.dirname(os.path.abspath(__file__)), check=True).stdout)
def mwu(a, b):
    v = sorted([(x, 0) for x in a] + [(x, 1) for x in b]); n, m = len(a), len(b); r = {}; i = 0; tie = 0
    while i < len(v):
        j = i
        while j < len(v) and v[j][0] == v[i][0]: j += 1
        for q in range(i, j): r[q] = (i + j + 1) / 2
        tie += (j - i) ** 3 - (j - i); i = j
    u = sum(r[q] for q in range(len(v)) if v[q][1] == 0) - n * (n + 1) / 2; N = n + m
    s = math.sqrt(n * m / 12 * (N + 1 - tie / (N * (N - 1))))
    return min(1, 2 * (1 - NormalDist().cdf((abs(u - n * m / 2) - .5) / s))) if s else 1
def fisher(a, n, b, m):
    p = lambda x: math.comb(n, x) * math.comb(m, a + b - x) / math.comb(n + m, a + b); o = p(a)
    return min(1, sum(p(x) for x in range(max(0, a + b - m), min(n, a + b) + 1) if p(x) <= o * (1 + 1e-9)))
sets = [(a.split("=")[0], one(os.path.abspath(a.split("=")[1]))) for a in sys.argv[1:]]
for name, s in sets:
    st = [x[1] for x in s if x[1]]; ki = [x[2] for x in s if x[2]]
    print(f"{name}: {len(s)} keys, start {median(st):.1f} ({len(st)}), kill {median(ki):.1f} ({len(ki)}), keys with a broken use {sum(bool(x[3]) for x in s)} of {len(s)}, uses {sum(x[4] for x in s)}, deaths {sum(len(x[5]) for x in s)} in {sum(bool(x[5]) for x in s)} keys")
    if name != sets[0][0]:
        f = sets[0][1]; print(f"   p: start {mwu([x[1] for x in f if x[1]], st):.2f}, kill {mwu([x[2] for x in f if x[2]], ki):.2f}, broken {fisher(sum(bool(x[3]) for x in f), len(f), sum(bool(x[3]) for x in s), len(s)):.2f}, keys with a death {fisher(sum(bool(x[5]) for x in f), len(f), sum(bool(x[5]) for x in s), len(s)):.2f}")
for x in sets[0][1]: print("  ", x[0], "start", x[1] and round(x[1], 1), "kill", x[2] and round(x[2], 1), "broken", x[3], "deaths", [round(d, 1) for d in x[5]])
