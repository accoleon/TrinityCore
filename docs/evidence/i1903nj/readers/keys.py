"""keys.py PICKLES REF.json: part 1. Per key: finished, time against 1921 s, deaths by role, wipes, forces, boss kill times; the time over the reference by stretch and by what the party did; time per route pull.
Seconds of a key: fight = party damage on creatures or creature damage on members, gaps up to 5 s closed; else recover = a member dead, or the first 60 s after the last one stood up;
else walk = the tank moved over 2 yd/s in that second; else wait."""
import sys, json, math, bisect, statistics as st, collections as C
import mj, ref
BOSS = ["The Hoardmonger", "Sentinel of Winter", "Nalorakk"]; STR = ["to Hoardmonger", "Hoardmonger", "to Sentinel", "Sentinel", "to Nalorakk", "Nalorakk"]; LIMIT = 1921
def spans(ts, gap=5):
    out = []
    for t in sorted(ts):
        if out and t - out[-1][1] <= gap: out[-1][1] = t
        else: out.append([t, t])
    return out
def classes(end, fights, tank, dead):
    """class of each whole second"""
    F = [False] * (int(end) + 2)
    for a, b in fights:
        for i in range(int(a), min(int(b) + 1, len(F))): F[i] = True
    pos = {}
    for t, x, y in tank: pos.setdefault(int(t), (x, y))
    ks = sorted(pos); out = []
    for i in range(int(end) + 1):
        if F[i]: out.append("fight"); continue
        if any(a <= i <= b for a, b in dead): out.append("recover"); continue
        j = bisect.bisect_right(ks, i) - 1; k = bisect.bisect_right(ks, i)
        v = 0
        if 0 <= j and k < len(ks) and ks[k] - ks[j] <= 6: v = math.dist(pos[ks[j]], pos[ks[k]]) / (ks[k] - ks[j])
        out.append("walk" if v > 2 else "wait")
    return out
route = lambda P: "keystone" if P["s"][0] == "c" else "keystone/blood"
def marks(kill, end):
    m = [0]
    for b in BOSS:
        m += list(kill[b]) if kill.get(b) else [None, None]
    return m
def build(P):
    ev = P["ev"]; r = P["mem"]; tank = next(g for g, x in r.items() if mj.role(x) == "tank"); o = {}
    comp = next(((e[0], e[4]) for e in ev if e[2] == "run" and e[3] == "keystone_complete"), None); end = min(comp[0] if comp else 2500, 2500, ev[-1][0]); o["comp"] = comp; o["end"] = end
    done = [e for e in ev if e[2] == "damage" and e[3] == "done" and e[4].get("target_entry")]; o["fights"] = spans([e[0] for e in done if e[0] <= end] + [e[0] for e in ev if e[2] == "damage" and e[3] == "taken" and (e[4].get("source_entry") or 0) > 200000 and e[0] <= end])
    died = [(e[0], e[1]) for e in ev if e[2] == "death" and e[3] == "died" and e[0] <= end]; up = [(e[0], e[1]) for e in ev if e[2] == "death" and e[3] == "revived"]
    dead = [(t, next((u for u, h in up if h == g and u > t), end)) for t, g in died]; o["died"] = died; rec = [(a, b + 60) for a, b in dead]
    w = []
    for e in ev:
        if e[2] == "wipe" and e[4].get("result") == "detected" and e[0] <= end and (not w or e[0] - w[-1] > 15): w.append(e[0])
    o["wipes"] = w; o["forces"] = max([e[4].get("forces", 0) for e in ev if e[3] in ("keystone_forces",)] or [0]); o["enc"] = [x for x in P["enc"] if x[0] in BOSS and x[1] <= end]
    o["kill"] = {b: next(((x[1], x[2]) for x in o["enc"] if x[0] == b and x[3] == "kill"), None) for b in BOSS}; o["cls"] = classes(end, o["fights"], [(e[0], e[5], e[6]) for e in ev if e[1] == tank and e[5] is not None], rec)
    way = ref.way(route(P)); E = {}; K = {}
    for e in ev:
        d = e[4]
        if e[2] == "pull" and e[3] == "engaged" and e[0] <= end: E.setdefault(d.get("guid"), (e[0], d.get("spawn_id") or 0, d.get("entry"), d.get("name")))
        if e[2] == "damage" and e[3] == "done" and d.get("killed"): K[d.get("target_guid")] = e[0]
    pl = C.defaultdict(list); off = []
    for g, (t, sp, en, nm) in E.items():
        if sp in way: pl[way[sp]].append((t, K.get(g), sp))
        elif sp and en not in (241812, 244100, 246404): off.append((round(t), nm, sp))
    o["pulls"] = pl; o["off"] = off; return o
def main():
    RF = json.load(open(sys.argv[2])); tb = {241812: 0, 244100: 1, 246404: 2}; rk = {b: (min(x[0] for x in RF["done"] if x[2] == e), max(x[0] for x in RF["done"] if x[2] == e)) for e, b in zip(tb, BOSS)}
    rc = classes(rk["Nalorakk"][1], spans([x[0] for x in RF["done"]] + [x[0] for x in RF["taken"] if x[2]]), RF["tank"], []); rm = marks(rk, 0); rp = ref.pulls(); size = C.Counter(ref.way().values())
    Q = {P["s"]: (P, build(P)) for P in mj.load(sys.argv[1])}
    print("party | key | finished s | against 1921 | against the reference 1823 | deaths tank/healer/dealer | wipes at s | forces of 729 | Hoardmonger pull, kill time (254) | Sentinel (256) | Nalorakk (243), least health")
    for s, (P, o) in Q.items():
        R = C.Counter(mj.role(P["mem"][g]) for t, g in o["died"]); c = o["comp"]
        def boss(b):
            f = [x for x in o["enc"] if x[0] == b]; k = o["kill"][b]
            return "-" if not f else f"{f[0][1]:.0f}, " + (f"{k[1] - k[0]:.0f} ({(k[1] - k[0]) / (rk[b][1] - rk[b][0]):.2f})" if k else f"none in {len(f)}, " + "%.0f %%" % min((x[4] for x in f if x[4] is not None), default=100)) + (f" on pull {len(f)}" if k and len(f) > 1 else "")
        el = c[1].get("elapsed_ms", 0) / 1000 if c else None
        print(s, "| +%d" % P["lv"], "|", f"{el:.0f} {'in time' if c[1].get('in_time') else 'over'}" if c else f"no ({o['end']:.0f})", "|", f"{el - LIMIT:+.0f}" if c else "-", "|", f"{c[0] - 1823:+.0f}" if c else "-", "|", f"{len(o['died'])}: {R['tank']}/{R['healer']}/{R['dealer']}", "|", len(o["wipes"]), [round(w) for w in o["wipes"]], "|", o["forces"], "|", " | ".join(boss(b) for b in BOSS))
    print("\nseconds per stretch: all = fight + recover + walk + wait\nstretch | reference | " + " | ".join(Q))
    tot = C.defaultdict(C.Counter)
    for i in range(6):
        cells = []
        for s, (m, cl) in [("ref", (rm, rc))] + [(s, (marks(o["kill"], o["end"]), o["cls"])) for s, (P, o) in Q.items()]:
            a, b = m[i], m[i + 1]
            if a is None: cells.append("-"); continue
            part = "" if b is not None else "*"; b = b if b is not None else len(cl); k = C.Counter(cl[int(a):int(b)]); tot[s].update(k)
            cells.append(f"{b - a:.0f}{part} = {k['fight']}+{k['recover']}+{k['walk']}+{k['wait']}")
        print(STR[i], "|", " | ".join(cells))
    print("all | " + " | ".join(f"{sum(k.values())} = {k['fight']}+{k['recover']}+{k['walk']}+{k['wait']}" for k in tot.values())); print("(* the stretch was not finished by the end of the key or 2500 s)")
    print("above the reference, whole key | - | " + " | ".join(" ".join(f"{x} {tot[s][x] - tot['ref'][x]:+d}" for x in ("fight", "recover", "walk", "wait")) for s in Q))
    BL = {s: v for s, v in Q.items() if route(v[0]) != "keystone"}
    print("\nroute pull (parties on the route blood) | creatures | reference first hit-last death (length) | per party first hit-last death (length), creatures")
    for r in sorted(size):
        cells = []
        for s, (P, o) in BL.items():
            v = o["pulls"].get(r)
            if not v: cells.append("-"); continue
            a = min(x[0] for x in v); kd = [x[1] for x in v if x[1]]; cells.append(f"{a:.0f}-{max(kd):.0f} ({max(kd) - a:.0f}) {len(v)}/{len(kd)}" if kd else f"{a:.0f}-? {len(v)}/0")
        print(r, "|", size[r], "|", f"{rp[r][0]:.0f}-{rp[r][1]:.0f} ({rp[r][1] - rp[r][0]:.0f})" if r in rp else "-", "|", " | ".join(cells))
    print("\norder of the first hits, and creatures off the route")
    for s, (P, o) in Q.items():
        print(s, " > ".join(str(r) for t, r in sorted((min(x[0] for x in v), r) for r, v in o["pulls"].items())), "| off:", "; ".join(f"{n} {sp} @{t}" for t, n, sp in o["off"]) or "none", "| missed route spawns:", ", ".join(f"{sp}({r})" for sp, r in ref.way(route(P)).items() if sp not in {x[2] for v in o["pulls"].values() for x in v}) or "none")
if __name__ == "__main__": main()
