"""The deaths of the party in the cached retail runs of keystone +21 or more and the way back of each.

usage: uv run --no-project --with click python3 retail_deaths.py [MIN_KEY]   (Warcraft Logs response cache only)
A death: a Deaths/Friendlies event, or (outside the cached Deaths pages) a damage event that leaves a player at 0 hit points, and the
stored run's own death list. `next cast`: the member's first cast after it."""
import math, sys
sys.argv.insert(1, "none")
from retail import mpc, runs
key = int(sys.argv[2]) if len(sys.argv) > 2 else 21
C = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
RES = {20484, 391054, 61999, 20707, 95750, 345130, 265116, 385403, 393795, 384893, 212040, 212036, 212048, 212051, 212056, 361178, 2006, 7328, 50769, 2008, 115178, 361227, 460905}
for rid, rec in runs(key):
    r = mpc.resolve_ref(rid, C); pl = r.players()
    _, ab = r.master()
    casts = r.events("Casts", "Friendlies", check=False)
    taken = r.events("DamageTaken", "Friendlies", check=False)
    dd = r.events("DamageDone", "Friendlies", check=False)
    out = {}
    for e in r.events("Deaths", "Friendlies", check=False):
        if e.get("targetID") in pl: out[(e["targetID"], round(r.fs(e["timestamp"])))] = "log"
    for e in taken:
        if e.get("targetID") in pl and e.get("hitPoints") == 0 and e.get("amount") and e.get("overkill"):
            k = (e["targetID"], round(r.fs(e["timestamp"])))
            if not any(a == k[0] and abs(b - k[1]) < 4 for a, b in out): out[k] = "overkill"
    print(f"== {rid} +{rec['mythic_level']} chests {rec['num_chests']}  stored deaths {[round(d['approximate_died_at'] / 1000) for d in rec['deaths']]}  found {len(out)}")
    act = sorted(r.fs(e["timestamp"]) for e in dd if e.get("targetID") not in pl)
    for (who, t), how in sorted(out.items(), key=lambda x: x[0][1]):
        mine = [e for e in casts if e.get("sourceID") == who and r.fs(e["timestamp"]) > t + 1.0 and e["type"] == "cast"]
        nxt = r.fs(mine[0]["timestamp"]) - t if mine else None
        res = [(round(r.fs(e["timestamp"]) - t, 1), ab.get(e["abilityGameID"], e["abilityGameID"]), e["type"]) for e in casts
               if e.get("targetID") == who and t - 1 < r.fs(e["timestamp"]) < t + 120
               and (e["abilityGameID"] in RES or any(w in str(ab.get(e["abilityGameID"], "")) for w in ("Rebirth", "Raise Ally", "Soulstone", "Resurrect", "Ancestral Spirit", "Revive", "Redemption", "Intercession", "Resuscitate", "Mass Return", "Ancestral Vision")))][:3]
        fight = [x for x in act if t < x]
        gap = None
        for a, b in zip([t] + fight, fight):
            if b - a > 4: gap = round(a - t, 1); break
        after = [x for x in fight if gap is not None and x > t + gap + 1]
        p = r.near(f"{who}.0", t, 6); q = r.near(f"{who}.0", t + (nxt or 0), 4)
        moved = round(math.hypot(p[1] - q[1], p[2] - q[2])) if p and q else None
        print(f"  {t:5d} {pl[who]['spec']:<24} {pl[who]['role']:<7} {how:<8} next cast {nxt and round(nxt, 1)} s  res {res}  fight ends +{gap}  next damage +{after and round(after[0] - t, 1)}  moved {moved} yd")
