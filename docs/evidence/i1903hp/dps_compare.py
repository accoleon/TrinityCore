"""dps_compare.py DB RUNS [FROM-TO fight seconds]: damage a second per member and ability on both sides over the same fight seconds, ours until
the first death (first pull of each party), the reference over the same length. Lines: casts a minute, hits a minute, damage a hit, crit
percent, damage a second, ours / reference, ordered by lost damage a second. Damage on the boss only. Uses the readers of tools/mplus-compare."""
import collections, importlib.machinery, importlib.util, json, sqlite3, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools/lib")); l = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
s = importlib.util.spec_from_loader("mpc", l); mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
SPEC = {268: "Brewmaster", 264: "Restoration", 71: "Arms", 260: "Outlaw", 103: "Feral"}
class P: pass
def ours(db, runs):
    """[(party, T, {guid: spec}, start ms, run)] of the first pull of each party in each run"""
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); out = []
    for run in runs:
        seen = set()
        for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
            m = c.execute("select guid,name,spec from encounter_player where encounter=?", (e,)).fetchall(); k = m[0][1][-2:]
            if k in seen: continue
            seen.add(k); d = c.execute("select min(t_ms) from encounter_death where encounter=?", (e,)).fetchone()[0]
            if d and d > 1e9: d -= o
            out.append((k, min(d if d else z - o, z - o) / 1e3, {g: SPEC[sp] for g, n, sp in m}, o, run))
    return c, out
def events(c, run, g, lo, hi):
    dmg, cast = [], []
    for t, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('done','cast_verified','cast_unverified') order by t", (run, g, lo, hi)):
        p = json.loads(p)
        if ty == "done":
            if p.get("target_entry") == 241812: dmg.append(((t - lo) / 1e3, p.get("spell") or 0, p.get("amount") or 0, p.get("source_entry") or 0, p.get("crit"), p.get("kind")))
        elif p.get("why") not in mpc.NOT_CAST: cast.append(((t - lo) / 1e3, p["spell"]))
    return dmg, cast
def reference(x):
    ref = mpc.resolve_ref(x, mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")); f = next((ROOT / "docs/reference/mplus/den-of-nalorakk").glob(f"{x}.json"))
    p = next(p for p in json.loads(f.read_text())["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]
    act, _ = ref.master(); boss = {str(a) for a, v in act.items() if v.get("gameID") == 241812}; reference.other = {}
    al = mpc.ref_player_damage(ref, lo, hi); d = {a: [e for e in v if e[5].split(".")[0] in boss] for a, v in al.items()}; ca = mpc.ref_player_casts(ref, lo, hi); out = {}
    for a, v in ref.players().items():
        k = next((n for n in SPEC.values() if n.split()[0] in v["spec"]), v["spec"])
        out[k] = ([(e[0] - lo, *e[1:]) for e in d.get(a, [])], [(e[0] - lo, e[1]) for e in ca.get(a, [])])
        reference.other[k] = [(e[0] - lo, e[2], act[int(e[5].split(".")[0])].get("name")) for e in al.get(a, []) if e[5].split(".")[0] not in boss]
    return out, hi - lo
if __name__ == "__main__":
    c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); A, Z = (float(x) for x in sys.argv[3].split("-")) if len(sys.argv) > 3 else (0, RL); Z = min(Z, RL)
    sp = mpc.Spells(); T = sum(max(0, min(p[1], Z) - A) for p in pulls); print("pulls", len(pulls), "seconds until the first death", " ".join(f"{p[0]}:{p[1]:.0f}" for p in pulls), f"; reference kill {RL:.0f} s"); tot = [0, 0]
    for spec in SPEC.values():
        O, Q = collections.defaultdict(lambda: [0] * 4), collections.defaultdict(lambda: [0] * 4)
        for k, t, m, o, run in pulls:
            t = min(t, Z); g = next(x for x, y in m.items() if y == spec); d, ca = events(c, run, g, o, o + t * 1e3)
            for side, (dd, cc) in ((O, (d, ca)), (Q, R.get(spec, ([], [])))):
                for e in dd:
                    if A <= e[0] <= t: v = side[("pet " if e[3] else "") + sp.name(e[1])] if e[1] else side["pet melee" if e[3] else "melee"]; v[0] += e[2]; v[1] += 1; v[2] += bool(e[4])
                for e in cc:
                    if A <= e[0] <= t: side[sp.name(e[1])][3] += 1
        a, b = sum(v[0] for v in O.values()) / T, sum(v[0] for v in Q.values()) / T; tot[0] += a; tot[1] += b
        print(f"\n== {spec}: ours {a / 1e3:.0f}k a second, reference {b / 1e3:.0f}k, lost {(b - a) / 1e3:.0f}k")
        for n in sorted(set(O) | set(Q), key=lambda n: O[n][0] - Q[n][0])[:60]:
            x, y = O[n], Q[n]
            if max(x[0], y[0]) / T < 1500 and max(x[3], y[3]) / T * 60 < .4: continue
            f = lambda v: f"{v[3] / T * 60:5.1f} {v[1] / T * 60:6.1f} {v[0] / max(v[1], 1) / 1e3:6.0f}k {100 * v[2] / max(v[1], 1):3.0f}% {v[0] / T / 1e3:6.1f}k"
            print(f"{n[:30]:30} {f(x)} | {f(y)} | {(y[0] - x[0]) / T / 1e3:6.1f}k")
    oth = collections.Counter(); sec = collections.Counter()
    for v in reference.other.values():
        for t, a, n in v: oth[n] += a; sec[n, int(t)] += 1
    print("\nreference damage on other creatures in the fight, millions (seconds with a hit):", {n: (round(a / 1e6, 1), sum(1 for m, _ in sec if m == n)) for n, a in oth.most_common(8)}, "from", min(t for v in reference.other.values() for t, *_ in v), "to", max(t for v in reference.other.values() for t, *_ in v))
    print(f"\nparty: ours {tot[0] / 1e3:.0f}k, reference {tot[1] / 1e3:.0f}k")
