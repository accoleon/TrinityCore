"""ours_need.py: the same table as need.py for our recorded gathers of 7 and more creatures alive at once, and what the healer gives in seconds of real
need (a living member's last known health under 60%) against seconds without it, for both sides."""
import collections, pickle, statistics as st, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903eu"))
SETS = ("dd", "df", "dn", "de", "dg", "dj")


def series(taken, heals, role, n):
    """per second: loss tank / others, ext (healing from another member) raw and effective, self tank / others, lowest known health of the living, deficit"""
    S = [collections.Counter() for _ in range(n + 1)]; hp = {m: 1.0 for m in role}; mx = {}
    ev = sorted([(t[0], 0, t) for t in taken] + [(h[0], 1, h) for h in heals], key=lambda x: x[0]); i = 0
    for s in range(n + 1):
        while i < len(ev) and ev[i][0] < s + 1:
            _, k, x = ev[i]; i += 1
            if k == 0:
                S[s]["tank" if role[x[1]] == "t" else "others"] += x[4]; S[s]["absorbed"] += x[5] - x[6]; mx[x[1]] = x[8]
                if x[8]: hp[x[1]] = x[7] / x[8]
            else:
                side = "tank" if role[x[2]] == "t" else "others"
                if x[1] == x[2]: S[s]["self " + side] += x[4]
                else: S[s]["ext " + side] += x[4]
                if role[x[1]] == "h": S[s]["raw"] += x[4] + x[5]; S[s]["healer"] += x[4]; S[s]["healer ext"] += x[4] if x[1] != x[2] else 0
                if mx.get(x[2]): hp[x[2]] = min(1, hp[x[2]] + x[4] / mx[x[2]])
        up = {m: h for m, h in hp.items() if h > 0} or {None: 1.0}   # a dead member is not in need
        S[s]["low"] = min(up.values()); S[s]["deficit"] = sum((1 - h) * mx.get(m, 1.35e6) for m, h in up.items())
    return S


def alive(life, n):
    return [sum(a[0] - 1 <= s <= a[1] and a[3] > 5e5 for a in life.values()) for s in range(n + 1)]


def reference():
    import pack_lib as L
    r = L.mpc.resolve_ref("26582959", L.mpc.WclCache(L.RT / "cache" / "warcraftlogs")); pl = r.players(); ow = r.owner()
    role = {a: p["role"][0] for a, p in pl.items()}; f = lambda e: r.fs(e["timestamp"]) - 20
    tk = [(f(e), e["targetID"], 0, e["abilityGameID"], e.get("amount", 0), e.get("absorbed", 0), 0, e.get("hitPoints", 0), e.get("maxHitPoints", 0)) for e in r.events("DamageTaken", "Friendlies", 20, 219) if e.get("targetID") in pl]
    hl = [(f(e), ow.get(e.get("sourceID"), e.get("sourceID")), e["targetID"], e["abilityGameID"], e["amount"], e.get("overheal", 0)) for e in r.events("Healing", "Friendlies", 20, 219) if e["type"] == "heal" and e.get("targetID") in pl]
    hl = [h for h in hl if h[1] in pl]; al = L.alive_at(L.ref("26582959"))
    return tk, hl, role, [al[20 + s] for s in range(200)]


if __name__ == "__main__":
    F = [f for k in SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]
    tot = collections.defaultdict(lambda: collections.defaultdict(list)); need = collections.defaultdict(list); peak = collections.defaultdict(list)
    G = [("reference", *reference())]
    for f in F:
        n = int(f["o"]["fight_s"]) + 1; a = alive(f["life"], n); m = max(a); b = "7+" if m >= 7 else "4-6" if m >= 4 else "1-3"
        G.append((b, f["taken"], f["heals"], f["role"], a))
    for b, tk, hl, role, a in G:
        S = series(tk, hl, role, len(a) - 1)
        for s, x in enumerate(S):
            if a[s] >= 1:
                for c in ("tank", "others", "self tank", "self others", "ext tank", "ext others", "raw", "healer"): tot[b][c].append(x[c])
                tot[b]["alive"].append(a[s])
                need[b, "<40%" if x["low"] < .4 else "<60%" if x["low"] < .6 else "<80%" if x["low"] < .8 else "80%+"].append((x["healer ext"], x["healer"], x["raw"], x["ext tank"] + x["ext others"], a[s], x["deficit"]))
        e = [x["ext tank"] + x["ext others"] for x in S]; w = min(40, len(e)); peak[b].append(max(sum(e[i:i + w]) / w for i in range(len(e) - w + 1)))
    print("k a second over the seconds with a creature alive")
    for b, c in sorted(tot.items()): print(f"{b:10s} {len(c['alive']):6d} s", " ".join(f"{k} {st.mean(v) / (1 if k == 'alive' else 1e3):.{1 if k == 'alive' else 0}f}" for k, v in c.items()))
    print("best 40 s of healing from other members, k a second: quartiles, max")
    for b, v in sorted(peak.items()): print(f"{b:10s} n {len(v):4d}", [round(x / 1e3) for x in (st.quantiles(v, n=4) if len(v) > 1 else v)], round(max(v) / 1e3))
    print("by the lowest member's health: seconds, healer on others / healer in all / with overhealing / all members on another, k a second; creatures alive; missing health M")
    for (b, k), v in sorted(need.items()): print(f"{b:10s} {k:5s} {len(v):6d}", *(f"{st.mean(x[i] for x in v) / 1e3:6.0f}" for i in range(4)), f"{st.mean(x[4] for x in v):5.1f} {st.mean(x[5] for x in v) / 1e6:5.2f}")
