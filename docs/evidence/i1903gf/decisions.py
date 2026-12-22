"""decisions.py: every `decide` row of a recording replayed in time order through a build's BotGatherProjection.h. The entry rows are learned from the
same recording: damage a second as the server wrote it, the spike as this branch learns it (one creature's worst 5 s per fight, one step a fight).
  uv run/python3 decisions.py DB RUN PICKLE [--spike 0.18]   PICKLE: extract.py DB RUN PICKLE"""
import ctypes, json, math, os, pickle, sqlite3, subprocess, sys, collections, statistics as st
from pathlib import Path
HERE = Path(__file__).resolve().parent; TREE = HERE.parents[2]; D = ctypes.c_double; W = 5000; TENDER = 241814
TMP = Path("/tmp/gf"); TMP.mkdir(exist_ok=True)
SEED = {}
import re
for l in (TREE / "sql/updates/characters/master/2026_12_21_01_characters_bot_gather_incoming.sql").read_text().splitlines():
    m = re.search(r"VALUES \((\d+),24,(\d+),(\d+),", l)
    if m: SEED[int(m[1])] = [float(m[2]), float(m[3])]
SEED[TENDER][1] = 0.0; SEED[245752] = list(SEED[241816])
def lib(name, header, subs=(), flags=()):
    d = TMP / name; d.mkdir(exist_ok=True); h = Path(header).read_text()
    for a, b in subs: assert h.count(a) == 1, a; h = h.replace(a, b)
    (d / "BotGatherProjection.h").write_text(h); (d / "BotGatherCasts.h").write_text((TREE / "src/server/game/Bots/BotGatherCasts.h").read_text())
    (d / "Define.h").write_text("#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n")
    subprocess.run(["g++", "-std=c++20", "-O2", "-shared", "-fPIC", *flags, f"-I{d}", str(HERE / "project.cpp"), "-o", str(TMP / f"{name}.so")], check=True)
    L = ctypes.CDLL(str(TMP / f"{name}.so")); P = ctypes.POINTER(D)
    L.project.argtypes = [ctypes.c_int, P, ctypes.c_int, P, D, D, D, ctypes.c_int, D, D, D, P, P, P]; L.caster.argtypes = [ctypes.c_int] + [D] * 6
    L.health.argtypes = [ctypes.c_int, D]; L.interrupt.argtypes = [D, D, ctypes.c_int]; L.stop.argtypes = [D, D, D] + [ctypes.c_int] * 3; return L
KICKS = [(15, 0, 0)] * 4 + [(12, 0, 1)]; STOPS = [(60, 0, 3, 1, 1, 1), (45, 0, 4, 0, 0, 1), (30, 0, 4, 0, 1, 0), (30, 0, 4.6, 0, 1, 0), (120, 0, 5, 0, 0, 0)]
mult = lambda k: 1.07 ** max(min(k, 10) - 1, 0) * 1.1 ** max(k - 10, 0)

class Rec:
    def __init__(s, db, run, pk):
        c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot")); s.T, s.A = pickle.load(open(pk, "rb"))
        s.K = {}; s.lv = {}; s.ev = []; s.dead = collections.defaultdict(dict)
        for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (run,)):
            d = json.loads(p)
            if d["result"] == "running" and n[g][-2:] not in s.K: s.K[n[g][-2:]] = t; s.lv[n[g][-2:]] = d["level"]
        for t, g, ty, p in c.execute("select t,guid,type,payload from event where run_id=? and feature='pull' and type in ('capacity','kill') order by id", (run,)):
            d = json.loads(p); s.ev.append((t, n[g][-2:], ty, d))
            if ty == "kill": s.dead[n[g][-2:]].setdefault(d["spawn_id"], t)
        s.hp = collections.defaultdict(dict); mx = collections.defaultdict(list)
        for r in s.T:
            if r[9]: mx[r[1]].append(r[9])
        s.max = {k: st.median(v) for k, v in mx.items()}
        s.by = collections.defaultdict(list)
        for r in s.T: s.by[r[1][-2:]].append(r)
        for v in s.by.values(): v.sort(key=lambda r: r[0])
        H = collections.defaultdict(list)
        for g, p in c.execute("select guid,payload from event where run_id=? and feature='damage' and type='done' and map=2825", (run,)):
            d = json.loads(p); s.hp[(n[g][-2:], d.get("target_guid"))][0] = s.hp[(n[g][-2:], d.get("target_guid"))].get(0, 0) + d["amount"]; s.hp[(n[g][-2:], d.get("target_guid"))][1] = d["target_entry"]
            if d.get("killed"): s.hp[(n[g][-2:], d.get("target_guid"))][2] = 1
        for (p, _), v in s.hp.items():
            if v.get(2) and p in s.lv: H[v[1]].append(v[0] / mult(s.lv[p]))
        s.health = {e: st.median(v) for e, v in H.items()}
    def windows(s, p, e, a, b):
        """per member and creature of the entry: (5 s sum, seconds the creature had fought at the window's first hit)"""
        q = collections.defaultdict(list); w = []
        for r in s.by[p]:
            if a <= r[0] <= b and r[3] == e and not r[1].startswith("Viado") and r[5] + r[6] > 0: q[(r[1], r[2])].append((r[0], r[5] + r[6]))
        for (m, src), L in q.items():
            f = max(s.A.get((p, src), (a,))[0], a); i = 0
            for j in range(len(L)):
                while L[j][0] - L[i][0] >= W: i += 1
                w.append((sum(x[1] for x in L[i:j + 1]), max(0, (L[i][0] - f) / 1000)))
        return w

read = lambda f: [x.split("\t") for x in (HERE / f).read_text().splitlines()[1:]]
ROUTE = {}; [ROUTE.setdefault(int(r[4]), int(r[2])) for r in read("route.tsv")]
SP = {int(r[0]): (int(r[1]), float(r[2]), float(r[3]), int(r[5]) if r[5] not in ("NULL", "") else 0) for r in read("spawns.tsv")}
CH = collections.defaultdict(list); [CH[int(r[0])].append(int(r[2])) for r in read("chain.tsv")]
dist = lambda a, b: math.hypot(SP[a][1] - SP[b][1], SP[a][2] - SP[b][2])

def units(alive):
    pulls = collections.defaultdict(list); out = {}
    for s in alive: pulls[ROUTE.get(s, 9999)].append(s)
    for k, v in pulls.items():
        packs = []
        for x in v:
            j = [p for p in packs if any(dist(x, y) <= 10 or (SP[x][3] and SP[x][3] == SP[y][3]) for y in p)]; packs = [p for p in packs if p not in j] + [sum(j, []) + [x]]
        out[k] = packs
    return out

def bodies(R, d, p):
    mem = [x.split(":") for x in d["members"].split()]; inc = {m[0]: float(m[2][:-1]) + .01 for m in mem if m[1] != "t"}; s = sum(inc.values()); b = []
    for m in mem:
        mx = R.max.get(m[0], 1.05e6); b.append((m[1] == "t", mx, mx, d["tank_reach"] if m[1] == "t" else d["other_reach"] * inc[m[0]] / s, d["tank_own"] if m[1] == "t" else d["other_own"]))
    return b

def project(L, R, d, p, tg, rows, draw):
    k = d["key_level"]; q = mult(k) / mult(24); L.clear()
    for e, h in R.health.items(): L.health(e, h * mult(k))
    L.caster(TENDER, 1.5, 3.6, 2.5, 549e3 * q / 5, 549e3 * q / 5, 0); L.caster(TENDER, 9.5, 31, 3.5, 0, 0, .2)
    for x in KICKS: L.interrupt(*x)
    for x in STOPS: L.stop(*x)
    t = []
    for s, a in tg:
        e = SP[s][0]; tk, ot, sp, fr = rows(e, k); t += [R.health.get(e, 1.5e6) * mult(k), e, tk, ot, sp if sp > 0 else 10 * ot, a, fr, 0, STACK.get(e, .18)]
    b = [x for z in bodies(R, d, p) for x in z]; r = [D(), D(), D()]
    L.project(len(tg), (D * len(t))(*t), len(b) // 5, (D * len(b))(*b), draw, d["d1"], d["aoe_exp"], int(d["lust"]), 1.0, d["burst_ready"], d["party_heal"], *r)
    return r[0].value, r[1].value

def candidates(L, R, t, p, d, rows):
    """the server's candidates: (creatures, kill s, first end s, targets) until the first that fails"""
    alive = [s for s in CH[d["chain"]] if s in SP and R.dead[p].get(s, 1e18) > t]; U = units(alive); took = [int(x.split(".")[0]) for x in d["route_pulls"].split(",") if x]
    packs = [(k if k != 9999 else 268435454, P) for k in sorted(U) for P in U[k]]
    if not packs: return None, 0
    base = {next((i for i, x in enumerate(packs) if x[0] == took[0]), 0)}
    out = []; last = None; ln = lambda a, b: any(dist(x, y) <= 10 for x in packs[a][1] for y in packs[b][1])
    for n in range(len(packs) + 1):
        T = set(base) | set(range(n))
        while True:
            g = [i for i in range(len(packs)) if i not in T and any(ln(i, j) for j in T)]
            if not g: break
            T |= set(g)
        if T == last: continue
        last = T; w = 0.0; f = None; tg = []
        for i in sorted(T):
            P = packs[i][1]
            if f: w += dist(f, P[0])
            f = P[0]; tg += [(x, w / 8) for x in P]
        ks, sv = project(L, R, d, p, tg, rows, max(d["proj_draw_s"] if len(tg) == d["chosen"] else 0, w / 8 + 4, 9)); out.append((len(tg), ks, sv, tg))
        if (ks < 0 or sv >= 0) and len(out) > 1: break
    return out, sum(len(x[1]) for x in packs)

class Rows:
    """the entry rows as this branch learns them; the damage a second is the recording's"""
    def __init__(s, seed, fr, two_sided=True): s.r = {(e, 24): [*SEED[e], seed.get(e, 0), fr.get(e, 0), 10.0 if e in seed else 0.0] for e in SEED}; s.two = two_sided
    def find(s, e, k):
        c = [x for x in s.r if x[0] == e]
        if not c: return None
        b = min(c, key=lambda x: abs(x[1] - k)); q = 1 if b[1] == k else mult(k) / mult(b[1]); v = s.r[b]; return [v[0] * q, v[1] * q, v[2] * q, v[3], v[4]]
    def __call__(s, e, k):
        v = s.find(e, k); return (120e3, 60e3, 0, 0) if not v else (v[0], v[1], v[2] if v[4] >= 3 else 0, v[3])
    def learn(s, e, k, q, wins):
        v = s.r.get((e, k)); 
        if v is None: v = s.find(e, k) or [0, 0, 0, 0, 0]; v[4] = min(v[4], 10); s.r[(e, k)] = v
        known = v[2] if v[4] >= 3 else 0; hit = max((w[0] for w in wins), default=0); step = 1 / (min(v[4], 20) + 1)
        fr = next((w[1] for w in sorted(wins, key=lambda w: w[1]) if known > 0 and w[0] >= known / 2), None)
        v[0], v[1] = q["row_tank_dps"], q["row_other_dps"]; v[2] += (hit - v[2]) * step
        if fr is not None and (s.two or fr < v[3]): v[3] += (fr - v[3]) * step
        v[4] = min(v[4] + 1, 20)

def replay(R, L, rows, show=False):
    pend = collections.defaultdict(list); out = []
    for t, p, ty, d in R.ev:
        if p not in R.K or ty != "capacity": continue
        if d["result"] == "incoming": pend[p].append(d)
        elif d["result"] == "learn":
            for q in pend.pop(p, []): rows.learn(q["entry"], q["key_level"], q, R.windows(p, q["entry"], t - d["seconds"] * 1000 - 3000, t + 200))
        elif d["result"] == "decide":
            c, ceil = candidates(L, R, t, p, d, rows)
            if not c: continue
            ok = [x for x in c if x[1] >= 0 and x[2] < 0]; ch = ok[-1] if ok else c[0]
            out.append(dict(p=p, t=(t - R.K[p]) / 1000, d=d, chosen=ch[0], surv=ch[2], ceil=ceil, forced=not ok, cand=[(x[0], round(x[1], 1), round(x[2], 1)) for x in c], tg=[SP[x][0] for x, _ in ch[3]]))
    return out

def summary(name, R, O):
    for lv in (20, 24):
        first = set(); second = set(); F = S0 = n = cs = ce = oc = of = oz = 0; sec = []
        for o in O:
            if R.lv[o["p"]] != lv: continue
            if o["p"] not in first: first.add(o["p"]); continue
            n += 1; F += o["forced"]; S0 += o["forced"] and 0 <= o["surv"] < .5; cs += o["chosen"]; ce += o["ceil"]; oc += o["d"]["chosen"]; of += o["d"]["reason"] == "forced"; oz += o["d"]["reason"] == "forced" and 0 <= o["d"]["proj_survival_s"] < .5
            if o["p"] not in second: second.add(o["p"]); sec.append((o["p"], o["d"]["chosen"], o["chosen"], o["ceil"]))
        print(f"{name} +{lv}: {n} decisions after the first; forced {of} -> {F}, at 0 s {oz} -> {S0}; creatures chosen {oc} -> {cs} of {ce}; second gather (recorded -> replayed of ceiling) " + " ".join(f"{a}:{b}->{c}/{d}" for a, b, c, d in sec))
STACK = {241813: .19, 241814: .10, 241816: 0.0, 245752: 0.0, 245855: .11}   # the part each further creature adds (hits.py), 0.18 over all entries
SPIKE = {241813: 418e3, 241814: 313e3, 241816: 1071e3, 245752: 999e3, 245855: 1268e3, 241874: 96e3, 245146: 1012e3, 250478: 808e3, 241869: 745e3, 241876: 635e3, 241911: 530e3, 245139: 242e3}
FROM = {245855: 9.8}
if __name__ == "__main__":
    R = Rec(sys.argv[1], int(sys.argv[2]), sys.argv[3]); H = TREE / "src/server/game/Bots/BotGatherProjection.h"; L = lib("now", H)
    same = tot = 0
    if "--variants" in sys.argv:
        keep = dict(STACK)
        for nm, stk, two in (("0.18 for every entry, first spike lowered only", {}, False), ("0.18 for every entry", {}, True), ("own part, first spike lowered only", keep, False), ("own part (this branch)", keep, True)):
            STACK.clear(); STACK.update(stk); summary(nm, R, replay(R, L, Rows(SPIKE, FROM, two)))
        sys.exit()
    O = replay(R, L, Rows(SPIKE, FROM))
    for o in O: tot += 1; same += o["ceil"] == o["d"]["ceiling"]
    print(f"decisions {tot}, ceiling as recorded in {same}"); summary("this branch", R, O)
    for o in O:
        print(o["p"], round(o["t"]), "recorded", o["d"]["chosen"], "of", o["d"]["ceiling"], o["d"]["reason"], o["d"]["proj_survival_s"], "| replayed", o["chosen"], "of", o["ceil"], "forced" if o["forced"] else "passes", o["cand"], dict(collections.Counter(o["tg"])) if o["forced"] else "")
