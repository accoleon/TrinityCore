"""standlib.py: every gather stand of 5 and more creatures before The Hoardmonger, references and ours in one shape (../i1903eu/pack_lib.py's sides).
A reference's stand is the first of two tank seconds under 7.5 yd/s after the gather's first contact (mplus-compare ref_gathers); ours is the chain's `stand` row.
Times are seconds from the stand. rows(): [Stand]; Stand.dmg / casts {spec: rows}, .alive(k) creatures between first and last hit at second k, .res {spec: [(t, spell, power, max)]}."""
import json, pickle, sqlite3, sys
from collections import defaultdict
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE.parent / "i1903eu"))
import pack_lib as L
mpc = L.mpc
L.ARCH["dn"] = "i1903dn/bots-events-final.sqlite.zst:3"
DPS = ("Warrior-Arms", "Druid-Feral", "Rogue-Outlaw"); SPECS = DPS + ("Monk-Brewmaster",)
R24 = "26582959"; REFS = [k for k, v in L.REFS.items() if int(v[1:]) >= 21]
LO, HI = -25, 45


class Stand:
    def alive(self, k): return self.n.get(k, 0)


def make(s, S, begin, end, n, label, key, ref):
    q = Stand(); q.S, q.begin, q.end, q.pack, q.label, q.key, q.ref = S, begin - S, end - S, n, label, key, ref
    al = L.alive_at(s); q.n = {k: al.get(int(S) + k, 0) for k in range(LO, HI)}
    q.dmg = {sp: [(x[0] - S, *x[1:]) for x in s.dmg.get(sp, ()) if LO <= x[0] - S < HI] for sp in SPECS}
    q.casts = {sp: [(t - S, a) for t, a in s.casts.get(sp, ()) if LO <= t - S < HI] for sp in SPECS}
    q.allcasts = {sp: [(t - S, a) for t, a in s.casts.get(sp, ()) if -400 <= t - S < HI] for sp in SPECS}
    q.res = defaultdict(list); q.pos = {}
    return q


def ref_rows(sel):
    s = L.ref(sel); r = mpc.resolve_ref(sel, mpc.WclCache(L.RT / "cache" / "warcraftlogs")); pl = r.players(); out = []
    gs = [g for g in mpc.ref_gathers(r, 5) if g["stand"] is not None and g["stand"] < s.hi - 5]
    ev = r.events("Casts", "Friendlies", 0, s.hi, check=False)
    for i, g in enumerate(gs):
        end = min([s.hi] + [x["begin"] for x in gs[i + 1:i + 2]])
        q = make(s, g["stand"], g["contact"], end, g["creatures"], f"{L.REFS[sel]} #{i + 1}", sel, True)
        for e in ev:
            if e.get("sourceID") in pl and e.get("resourceActor") == 1 and LO <= r.fs(e["timestamp"]) - q.S < HI:
                for c in e.get("classResources") or []:
                    q.res[pl[e["sourceID"]]["spec"], c["type"]].append((r.fs(e["timestamp"]) - q.S, e["abilityGameID"], c["amount"], c["max"]))
        for a, p in pl.items(): q.pos[p["spec"]] = [(x[0] - q.S, x[1], x[2]) for x in r.positions().get(f"{a}.0", []) if LO <= x[0] - q.S < HI]
        out.append(q)
    return out


def our_rows(key):
    out = []
    for s in L.ours(key):
        con = sqlite3.connect(f"file:{s.path}?mode=ro&immutable=1", uri=True); gl = ",".join(map(str, s.guids)); ch = {}
        for t, p in con.execute(f"select t,payload from event where guid in ({gl}) and run_id=? and feature='pull' and type='chain' and t between ? and ? order by t",
                                (s.run, s.start, s.start + int(s.hi * 1000))):
            d = json.loads(p); c = ch.setdefault(d.get("chain"), {}); c.setdefault(d.get("result"), ((t - s.start) / 1000, d))
        st = sorted((v["stand"][0], v.get("begin", v["stand"])[0], v["stand"][1].get("fighting", 0), c) for c, v in ch.items() if "stand" in v)
        for i, (S, b, n, c) in enumerate(st):
            end = min([s.hi] + [x[1] for x in st[i + 1:i + 2]])
            q = make(s, S, b, end, n, f"{s.label} chain {c}", key, False)
            if max(q.n[k] for k in range(0, 15)) < 5 or end - S < 5: continue
            q.deaths = [(g, t - S) for g, t in s.deaths]; q.dead = {s.guids[g]["spec"]: min([t for h, t in q.deaths if h == g and t > -5] or [999]) for g in s.guids}
            t0 = s.start + int(S * 1000)
            for g, m in s.guids.items():
                for t, p in con.execute("select t,payload from event where guid=? and t between ? and ? and feature='rotation' and type='cast_verified'", (g, t0 + LO * 1000, t0 + HI * 1000)):
                    d = json.loads(p)
                    if d.get("power_before", -1) >= 0: q.res[m["spec"], -1].append(((t - (d.get("read_ms") or 0) - t0) / 1000, d["spell"], d["power_before"], 0))
                q.pos[m["spec"]] = [((t - t0) / 1000, x, y) for t, x, y in con.execute("select t,x,y from event where guid=? and t between ? and ? and x is not null", (g, t0 + LO * 1000, t0 + HI * 1000))]
            q.holds = {m["spec"]: [((t - t0) / 1000, json.loads(p)["what"]) for t, p in con.execute("select t,payload from event where guid=? and t between ? and ? and type='threat_hold'", (g, t0 + LO * 1000, t0 + HI * 1000))] for g, m in s.guids.items()}
            q.collapsed = next((v[0] - S for r in ("collapsed", "collapse_bound") if (v := ch[c].get(r))), None); q.row = ch[c]; q.db = (s.path, s.run, s.start, s.group)
            out.append(q)
    return out


def rows():
    p = Path("/tmp/fp/stands.pkl")
    if p.exists(): return pickle.loads(p.read_bytes())
    out = [q for k in REFS for q in ref_rows(k)]
    for k in L.ARCH: out += our_rows(k)
    p.write_bytes(pickle.dumps(out)); return out


if __name__ == "__main__":
    import standlib; al = standlib.rows()
    for q in al:
        if q.ref: print(q.label, f"stand {q.S:.0f} contact {q.begin:.1f} end {q.end:.0f} creatures {q.pack}; alive at -5/0/5/10/20/30/40", [q.alive(k) for k in (-5, 0, 5, 10, 20, 30, 40)])
    o = [q for q in al if not q.ref]; print("ours", len(o), "stands;", {k: sum(q.key == k for q in o) for k in L.ARCH}, "peak 0-15 s 5-7/8-10/11+", [sum(a <= max(q.n[k] for k in range(15)) <= b for q in o) for a, b in ((5, 7), (8, 10), (11, 99))])
