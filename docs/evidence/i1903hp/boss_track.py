"""boss_track.py DB RUNS: where The Hoardmonger stands and how far the tank is, second by second, in the reference (positions in its log) and in ours (positions in
the tank's rows); first line per side: seconds with the tank more than 10 yd from the boss, melee swings the tank took a minute."""
import collections, json, math, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")])
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")); act, _ = ref.master(); pl = ref.players(); tank = next(a for a, v in pl.items() if "Brew" in v["spec"]); boss = {a for a, v in act.items() if v.get("gameID") == 241812}
lo, hi = 270.003, 507.466; B, K = {}, {}
for kind, side in (("DamageDone", "Friendlies"), ("DamageTaken", "Friendlies"), ("Healing", "Friendlies"), ("Casts", "Friendlies"), ("Casts", "Enemies")):
    try: ev = ref.events(kind, side, lo, hi, check=False)
    except Exception: continue
    for e in ev:
        if "x" not in e: continue
        who = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID"); t = int(ref.fs(e["timestamp"]) - lo); p = (e["x"] / 100, e["y"] / 100)
        if who in boss: B.setdefault(t, p)
        if who == tank: K.setdefault(t, p)
S = sorted(set(B) & set(K)); D = [math.dist(B[t], K[t]) for t in S]; sw = sum(1 for e in ref.events("DamageTaken", "Friendlies", lo, hi, check=False) if e.get("abilityGameID") == 1 and e.get("targetID") == tank and e.get("sourceID") in boss)
print(f"reference: {len(S)} s with both positions, tank over 10 yd off in {sum(d > 10 for d in D)}, median {sorted(D)[len(D) // 2]:.1f} yd; boss swings at the tank a minute {sw / (hi - lo) * 60:.1f}")
print("  t boss tank-distance:", " ".join(f"{t}:({B[t][0]:.0f},{B[t][1]:.0f}){math.dist(B[t], K[t]):.0f}" for t in S[::4]))
for k, t, m, o, run in pulls:
    g = next(x for x, y in m.items() if y == "Brewmaster"); P = {}
    for x, X, Y, p in c.execute("select t,x,y,payload from event where run_id=? and guid=? and t between ? and ? and (type='cast_verified' or type='stand' or type='cast' or type='geometry' or type='posture')", (run, g, o, o + t * 1e3)):
        p = json.loads(p); d = p.get("cast_distance") if p.get("target_entry") == 241812 else math.dist((p["boss_x"], p["boss_y"]), (X, Y)) - 6 if p.get("boss_x") else None
        if d is not None and int((x - o) / 1e3) not in P: P[int((x - o) / 1e3)] = d
    sw = c.execute("select count(*) from event where run_id=? and guid=? and t between ? and ? and type='taken' and payload like '%\"kind\":\"melee\"%' and payload like '%241812%'", (run, g, o, o + t * 1e3)).fetchone()[0]
    v = list(P.values()); print(f"ours {run} {k}: {len(v)} readings, over 6 yd off the boss's edge {100 * sum(d > 6 for d in v) / max(1, len(v)):.0f} percent; swings a minute {sw / t * 60:.1f}")
