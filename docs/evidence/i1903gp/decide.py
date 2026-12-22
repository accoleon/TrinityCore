"""decide.py: every pull decision of party run 1 in time order (../i1903gf/decisions.py) through the rule before (../i1903gf) and now, the rows learned from the same recording as each build learns them.
  extract: python3 ../i1903gf/extract.py /home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite 50 /tmp/gp/pr1.pkl"""
import sqlite3, json, sys, collections
from model import *
import model as M
DB = "/home/accoleon/wowmidnight-runtime/evidence/i1903ea/party-run-1.sqlite"; NOWDROP = False
def heals(db, run):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot")); H = collections.defaultdict(list)
    for t, p in c.execute("select t,payload from event where run_id=? and feature='heal' and type='done' and map=2825 order by t", (run,)):
        d = json.loads(p)
        if d["effective"] and d["target"]: H[d["target"][-2:]].append((t, d["target"], d["effective"]))
    return H
class Rows(G.Rows):
    def __init__(s, seed, fr, drop=None): super().__init__(seed, fr); s.drop = {(e, 24): v for e, v in (drop or {}).items()}
    def dropof(s, e, k):
        c = [x for x in s.drop if x[0] == e]
        if not c: v = s.find(e, k); return .8 * (v[2] if v and v[2] > 0 else 10 * (v[1] if v else 60e3))
        b = min(c, key=lambda x: abs(x[1] - k)); return s.drop[b] * mult(k) / mult(b[1])
    def learn(s, e, k, q, wins): s.fights = min((s.r.get((e, k)) or s.find(e, k) or [0] * 5)[4], 10 if (e, k) not in s.r else 60); super().learn(e, k, q, wins)
def project(L, R, d, p, tg, rows, draw):
    k = d["key_level"]; x = mult(k) / mult(24); L.clear()
    for e, h in R.health.items(): L.health(e, h * mult(k))
    L.caster(TENDER, 1.5, 3.6, 2.5, 549e3 * x / 5, 549e3 * x / 5, 0); L.caster(TENDER, 9.5, 31, 3.5, 0, 0, .2)
    [L.interrupt(*y) for y in G.KICKS]; [L.stop(*y) for y in G.STOPS]; t = []
    for s, a in tg:
        e = G.SP[s][0]; tk, ot, sp, fr = rows(e, k); t += [R.health.get(e, 1.5e6) * mult(k), e, tk, ot, sp if sp > 0 else 10 * ot, a, fr, 0, .17 if NOWDROP else G.STACK.get(e, .18), rows.dropof(e, k)]
    b = [y for z in G.bodies(R, d, p) for y in z]; r = [D(), D(), D()]
    L.project(len(tg), (D * len(t))(*t), len(b) // 5, (D * len(b))(*b), draw, d["d1"], d["aoe_exp"], int(d["lust"]), 1.0, d["burst_ready"], d["party_heal"], *r)
    return r[0].value, r[1].value
def replay(R, L, rows, H, now):
    global NOWDROP; NOWDROP = now; G.project = project; keep = R.windows
    if now:
        learn = rows.learn; ctx = {}
        def windows(p, e, a, b): ctx.update(p=p, a=a, b=b); return keep(p, e, a, b)
        def both(e, k, q, wins):
            p, a, b = ctx["p"], ctx["a"], ctx["b"]; tk = [(r[0] / 1e3, r[1], r[2], r[3], r[4], r[5], r[6], 0, r[9], bool(r[10])) for r in R.by[p] if a <= r[0] <= b]
            end = min([x[0] for x in tk if x[9]] or [1e18]); f = dict(tank=next((x[1] for x in tk if x[1].startswith("Viad")), None), taken=[x for x in tk if x[3] == e and x[0] <= end], heals=[(t / 1e3, None, m, h) for t, m, h in H[p] if a <= t <= b])
            seen = max([v[2] for w in drops(f).values() for v in w], default=0); old = rows.dropof(e, k); learn(e, k, q, wins); rows.drop[e, k] = L.learn(old, seen, rows.fights)
        R.windows = windows; rows.learn = both
    O = G.replay(R, L, rows); R.windows = keep; return O
if __name__ == "__main__":
    R = G.Rec(DB, 50, "/tmp/gp/pr1.pkl"); H = heals(DB, 50); X = {}
    for nm, L, rows, now in (("before", BEFORE(), Rows(G.SPIKE, G.FROM), False), ("now", M.NOW(), Rows(G.SPIKE, G.FROM, {**NEW["drop"], 245567: 22e3, 241874: 217e3, 241911: 480e3, 250478: 422e3, 241872: 0, 241876: 611e3}), True)):
        X[nm] = replay(R, L, rows, H, now); G.summary(nm, R, X[nm])
        if now: print("learned drops at the end, k:", {f"{NAME.get(e, e)} +{k}": round(v / 1e3) for (e, k), v in sorted(rows.drop.items()) if e in NAME and k != 24 or e in NAME})
    dead = collections.defaultdict(list)
    for r in R.T:
        if r[10]: dead[r[1][-2:]].append(((r[0] - R.K.get(r[1][-2:], r[0])) / 1e3, r[1][:4]))
    print("+24 (and what died in the 120 s after the recorded choice): party, second, recorded, before, now, of; a Spirit in the gather now")
    for a, b in zip(X["before"], X["now"]):
        if R.lv[a["p"]] == 24 or a["chosen"] != b["chosen"]: print(f"   {a['p']} {a['t']:6.0f} s  recorded {a['d']['chosen']:2d}  before {a['chosen']:2d}{' forced' if a['forced'] else ''}  now {b['chosen']:2d}{' forced' if b['forced'] else ''}  of {a['ceil']}; {'Spirit' if 245855 in b['tg'] else '-'}; deaths {sum(a['t'] < t < a['t'] + 120 for t, _ in dead[a['p']])}; now " + " ".join(f"{n}:{k}/{s}" for n, k, s in b["cand"]))
