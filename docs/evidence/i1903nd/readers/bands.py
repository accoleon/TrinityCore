"""bands.py PICKLES REF.json REFHEAL.json: damage taken, absorbs by source and the paladin's casts a minute by the lowest member's health, the logged +24 run beside our keys.
Health: the last reading of each member in a heal or a hit. Our casts: the rotation's casts confirmed or not (cast_verified, cast_unverified), and the external casts."""
import sys, os, json, collections as C, statistics as st
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903mj/readers"))
import mj, keys
RF = json.load(open(sys.argv[2])); H = json.load(open(sys.argv[3])); NM = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "names.json"))); B = [(97, 101), (90, 97), (75, 90), (50, 75), (35, 50), (0, 35)]
band = lambda h: next((b for b in B if b[0] <= h < b[1]), None)
def run(F, hp, casts, taken, end, dead=()):
    """hp [(t, member, pct)], casts [(t, spell)], taken [(t, member, health lost pct, absorbed pct)]"""
    hp = sorted(hp); cur = {}; i = 0; sec = C.Counter(); low = {}; by = C.defaultdict(C.Counter); under = C.Counter()
    for a, b in F:
        t = a
        while t <= min(b, end):
            while i < len(hp) and hp[i][0] <= t: cur[hp[i][1]] = hp[i][2]; i += 1
            m = min([v for v in cur.values() if v > 0] or [100]); x = band(min(m, 100)); sec[x] += .25; low[round(t * 4)] = x
            for k in (50, 35):
                under[k] += .25 * sum(0 < v < k for v in cur.values())
            t = round(t * 4 + 1) / 4
    for t, s in casts:
        x = low.get(round(t * 4)) or low.get(round(t * 4) - 1)
        if x: by[x][s] += 1
    S = sum(sec.values()); return dict(S=S, sec=sec, by=by, under=under, taken=sum(x[2] for x in taken if x[0] <= end) / S, absorbed=sum(x[3] for x in taken if x[0] <= end) / S)
F = keys.spans([x[0] for x in RF["done"]] + [x[0] for x in RF["taken"] if x[2]])
R = run(F, [(x[0], x[2], 100 * x[8] / x[9]) for x in H["heal"] if x[8] is not None and x[9] and x[2]] + [(x[0], x[1], 100 * x[6] / x[7]) for x in RF["taken"] if x[6] is not None and x[7]], [(x[0], x[2]) for x in RF["casts"] if x[1] == "Holy"],
        [(x[0], x[1], 100 * x[4] / x[7], 100 * x[5] / x[7]) for x in RF["taken"] if x[7]], 1e9)
out = []; ab = C.Counter(); T = 0
for P in mj.load(sys.argv[1]):
    if P["s"][0] == "c": continue
    o = keys.build(P); g = next(k for k, v in P["mem"].items() if v == "Holy"); nm = {}; hp = []; tk = []; cs = []
    for t, w, f, y, d, *_ in P["ev"]:
        if f == "damage" and y == "taken" and w in P["mem"]:
            hp.append((t, P["mem"][w], 100 * d["hp"] / d["max_hp"])); tk.append((t, w, 100 * d["damage"] / d["max_hp"], 100 * d["absorbed"] / d["max_hp"]))
            for p in d.get("absorbs", "").split(","):
                if ":" in p: a, v = p.split(":"); ab[int(a)] += int(v)
        elif f == "heal" and y == "done" and str(d.get("target_guid", "")).startswith("Player") and d.get("target_max_hp"): hp.append((t, d["target"][:4], 100 * d["target_hp"] / d["target_max_hp"]))
        elif w == g and f == "rotation" and y in ("cast_verified", "cast_unverified", "external_cast"): cs.append((t, d.get("spell")))
    short = {v: k for k, v in mj.MEM.items()}; hp = [(t, short.get(m, m), v) for t, m, v in hp]
    r = run(o["fights"], hp, cs, tk, o["end"]); T += r["S"]; out.append((P["s"], P["lv"], r))
print("share of maximum health a second in combat, all five members: lost to damage | absorbed; seconds of a member under 50 % and 35 % a minute")
for n, r in [("log +24", R)] + [(f"{s} +{l}", r) for s, l, r in out]: print(f"{n:8} {r['taken']:.1f} | {r['absorbed']:.1f} | {r['under'][50]/r['S']*60:.1f} {r['under'][35]/r['S']*60:.1f}")
print("absorbed k a second, ours", [(k, NM.get(str(k), ""), round(v / T / 1e3, 1)) for k, v in ab.most_common(14)])
for x in B:
    q = C.Counter(); s = 0
    for _, _, r in out: q.update(r["by"][x]); s += r["sec"][x]
    f = lambda c, s: " ".join(f"{NM.get(str(k), k) or k} {v/s*60:.1f}" for k, v in c.most_common(13) if s and v / s * 60 >= .15)
    print(f"\nlowest member {x[0]}-{x[1]}: log {100*R['sec'][x]/R['S']:.0f} % of the time: {f(R['by'][x], R['sec'][x])} = {sum(R['by'][x].values())/max(1,R['sec'][x])*60:.1f}\n   ours {100*s/T:.0f} %: {f(q, s)} = {sum(q.values())/max(s,1)*60:.1f}")
