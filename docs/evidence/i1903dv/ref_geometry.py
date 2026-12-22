#!/usr/bin/env python3
"""Positions of the Sentinel of Winter fights of the reference runs: ref_geometry.py POS_DIR (written by ref_fetch.py). Seconds from the pull."""
import bisect, collections, glob, json, math, sys
C = (4587.1, -5213.5)   # the boss's spawn point; Warcraft Logs x, y are world -y, x (times 100)
def dist(a, b): return math.hypot(a[0] - b[0], a[1] - b[1])
class Run:
    def __init__(s, f):
        d = json.load(open(f)); s.d = d; s.lvl = d["level"]; s.t0 = d["t0_ms"]; s.len = d["len_s"]
        s.act = {a["id"]: a for a in d["actors"]}; s.ev = sorted(d["events"], key=lambda e: e["timestamp"])
        s.pos = collections.defaultdict(list)
        for e in s.ev:
            if "x" in e and "resourceActor" in e:
                k = (e["sourceID"], e.get("sourceInstance", 0)) if e["resourceActor"] == 1 else (e.get("targetID"), e.get("targetInstance", 0))
                s.pos[k].append((s.t(e), e["y"] / 100, -e["x"] / 100, e.get("hitPoints", 0), e.get("maxHitPoints", 0)))
        for v in s.pos.values(): v.sort()
        s.players = {i for i, a in s.act.items() if a["type"] == "Player" and any(k[0] == i for k in s.pos)}
        s.boss = next(((i, 0) for i, a in s.act.items() if a["name"] == "Sentinel of Winter"), None)
        s.core = {i for i, a in s.act.items() if a["name"] == "Fractured Shivercore"}
    def t(s, e): return round((e["timestamp"] - s.t0) / 1000, 2)
    def at(s, k, t, tol=1.5):
        v = s.pos.get(k) or s.pos.get((k[0], 1))
        if not v: return None
        i = bisect.bisect_left(v, (t,)); c = [x for x in v[max(0, i - 1):i + 1] if abs(x[0] - t) <= tol]
        return min(c, key=lambda x: abs(x[0] - t))[1:3] if c else None
    def n(s, i): return s.act.get(i, {}).get("subType", "?") if i in s.players else s.act.get(i, {}).get("name", "?")
def main():
    for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
        r = Run(f); print("\n+%d %s %.0f s" % (r.lvl, r.d["report"], r.len))
        c = [x[1:3] for x in r.pos.get(r.boss, []) or r.pos.get((r.boss[0], 1), []) if -2 < x[0] < r.len]
        print(" boss: n %d, max distance from its home %.1f, path" % (len(c), max((dist(x, C) for x in c), default=-1)), [(round(t), round(dist(p, C), 1)) for t in range(0, int(r.len), 10) for p in [r.at((r.boss[0], 0), t, 3)] if p])
        alld = [(dist(x[1:3], C), x[0], r.n(p)) for p in r.players for x in r.pos[(p, 0)] if 2 < x[0] < r.len]
        alld.sort(reverse=True)
        open_ = {}; wr = []
        for e in r.ev:
            if e["dt"] != "DebuffsF": continue
            if e.get("abilityGameID") in (1236289, 1297749):
                k = (e["targetID"], e["abilityGameID"])
                if e["type"] == "applydebuff": open_[k] = r.t(e)
                elif e["type"] == "removedebuff" and k in open_: wr.append((k[1], open_.pop(k), r.t(e), k[0]))
        for a, s, e, p in wr:
            q = [(x[0], x[1:3]) for x in r.pos[(p, 0)] if s - .6 <= x[0] <= e + .6]
            print("  %s %s %.1f-%.1f" % ("Wrath" if a == 1236289 else "Outside", r.n(p), s, e), ["%.1f: home %.1f boss %.1f (%.1f,%.1f)" % (t, dist(z, C), dist(z, r.at((r.boss[0], 0), t, 4) or (0, 0)), *z) for t, z in q][:7])
        # the farthest samples outside a Wrath aura
        no = [(d, t, n) for d, t, n in alld if not any(a == 1236289 and s - .7 <= t <= e + .7 for a, s, e, p in wr)]
        print("  farthest from home without Wrath:", ["%.1f@%.0f" % (d, t) for d, t, n in no[:8]])
        # Frozen Tempest: distances from the boss while it lasts
        for e in r.ev:
            if e.get("abilityGameID") == 1235656 and e["type"] == "cast" and e["dt"] == "CastsE":
                t = r.t(e); row = []
                for p in r.players:
                    v = [dist(x[1:3], r.at((r.boss[0], 0), x[0], 4) or C) for x in r.pos[(p, 0)] if t <= x[0] <= t + 8]
                    if v: row.append("%s %.0f/%.0f" % (r.n(p)[:7], sorted(v)[len(v) // 2], max(v)))
                print("  Tempest %.1f median/max yd from the boss:" % t, row)
        # Shivercores: spawn, death, snowdrift, rimeshatter
        spike = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235783 and e["type"] == "cast"]
        for k in sorted((k for k in r.pos if k[0] in r.core), key=lambda k: r.pos[k][0]):
            v = r.pos[k]; b = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235829 and e["dt"] == "CastsE" and e["type"] == "begincast" and (e["sourceID"], e.get("sourceInstance", 0)) == k]
            cc = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235829 and e["dt"] == "CastsE" and e["type"] == "cast" and (e["sourceID"], e.get("sourceInstance", 0)) == k]
            ki = [r.t(e) for e in r.ev if e["dt"] == "InterruptsF" and e.get("extraAbilityGameID") == 1235829 and (e.get("targetID"), e.get("targetInstance", 0)) == k]
            sd = [e for e in r.ev if e.get("abilityGameID") == 1234314 and e["type"] == "cast" and e["dt"] == "CastsE" and (e["sourceID"], e.get("sourceInstance", 0)) == k]
            sdt = r.t(sd[0]) if sd else None; dp = v[-1][1:3]
            ln = "  core %s first %.1f at (%.1f,%.1f) home %.1f moved %.1f maxhp %.1fM; shroud begun %s done %s kicked %s; dead %s" % (k[1], v[0][0], *v[0][1:3], dist(dp, C), max(dist(x[1:3], v[0][1:3]) for x in v), v[0][4] / 1e6, b, cc, ki, sdt)
            if sdt:
                near = sorted((round(dist(r.at((p, 0), sdt, 2) or (0, 0), dp), 1), r.n(p)[:7]) for p in r.players)
                rh = [(r.t(e), r.n(e["targetID"])[:7], (r.at((e["targetID"], 0), r.t(e), 1.5))) for e in r.ev if e.get("abilityGameID") == 1263590 and e["type"] == "damage" and sdt + 5 < r.t(e) < sdt + 7]
                det = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1263597 and e["type"] == "damage" and sdt + 7 <= r.t(e) < sdt + 9]
                ln += " near at death %s; rimeshatter %s detonation %s" % (near, [(t, n, "%.1f yd from core (%.1f,%.1f)" % (dist(p, dp), *p) if p else "-") for t, n, p in rh], det[:1])
            print(ln)
if __name__ == "__main__": main()
