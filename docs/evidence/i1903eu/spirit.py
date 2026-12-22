"""spirit.py: Spirit of Hunger 245855 against the members other than the tank before The Hoardmonger: Feast of Misery 1238687 casts begun and
interrupted, ticks of 1238725 per member and cast, the largest loss in any 5 s by source (Feast, melee), raw and after absorbs."""
import json, sqlite3, statistics as st
from collections import defaultdict
import pack_lib as L
FEAST = {1238725, 1238687}


def worst(rows, w=5.0):
    rows = sorted(rows); best = 0; j = 0; s = 0
    for i, (t, a) in enumerate(rows):
        s += a
        while t - rows[j][0] >= w:
            s -= rows[j][1]; j += 1
        best = max(best, s)
    return best


def feasts(rows):
    """groups of ticks on one member with gaps under 2 s"""
    out = []; last = -99
    for t, a in sorted(rows):
        if t - last > 2: out.append([])
        out[-1].append(a); last = t
    return out


def show(tag, per, casts, kicks):
    f = [x for m in per.values() for x in feasts(m["feast"])]
    if not f:
        print(tag, "no Feast tick on a non-tank; casts", casts, "interrupted", kicks); return
    w = {k: sorted(worst(m[k]) for m in per.values() if m[k]) for k in ("feast", "melee", "feast_net")}
    print(f"{tag}: Feast casts {casts}, interrupted {kicks}; ticks a member and cast {st.mean(len(x) for x in f):.1f} (most {max(len(x) for x in f)}), a tick {st.median(a for x in f for a in x) / 1e3:.0f}k raw; "
          + "; ".join(f"worst 5 s {k}: median member {st.median(v) / 1e3:.0f}k, most {v[-1] / 1e3:.0f}k ({len(v)} members)" for k, v in w.items() if v))


for sel in L.REFS:
    r = L.mpc.resolve_ref(sel, L.mpc.WclCache(L.RT / "cache" / "warcraftlogs")); actors, _ = r.master(); pl = r.players(); hi = L.ref(sel).hi
    try:
        ev = r.events("DamageTaken", "Friendlies", 0, hi)
    except Exception as e:
        print(sel, "damage taken not cached:", str(e)[:100]); continue
    tank = {a for a, p in pl.items() if "Brewmaster" in p["spec"] or p.get("role") in ("tank", "Tank")}
    per = defaultdict(lambda: defaultdict(list))
    for e in ev:
        if actors.get(e.get("sourceID"), {}).get("gameID") != 245855 or e.get("targetID") not in pl or e["targetID"] in tank: continue
        k = "feast" if e.get("abilityGameID") in FEAST else "melee"; t = r.fs(e["timestamp"])
        per[e["targetID"]][k].append((t, e.get("unmitigatedAmount") or e.get("amount", 0) + (e.get("absorbed") or 0)))
        if k == "feast": per[e["targetID"]]["feast_net"].append((t, e.get("amount", 0) + (e.get("absorbed") or 0)))
    try: c = [e for e in r.events("Casts", "Enemies", 0, hi, check=False) if e.get("abilityGameID") == 1238687]
    except Exception: c = []
    try: k = [e for e in r.events("Interrupts", "Friendlies", 0, hi, check=False) if e.get("extraAbilityGameID") == 1238687]
    except Exception: k = []
    show(f"ref {sel} {L.REFS[sel]}", per, f"{sum(e['type'] == 'begincast' for e in c)} begun {sum(e['type'] == 'cast' for e in c)} done", len(k))
for key in ("dd5", "df3", "dg6", "dj"):
    ps = L.ours(key); con = sqlite3.connect(f"file:{ps[0].path}?mode=ro&immutable=1", uri=True); per = defaultdict(lambda: defaultdict(list)); kicks = 0
    for s in ps:
        for g, m in s.guids.items():
            for t, p in con.execute("select t,payload from event where guid=? and t between ? and ? and feature='damage' and type='taken'", (g, s.start, s.start + s.hi * 1000)):
                if "245855" not in p: continue
                d = json.loads(p)
                if d.get("source_entry") != 245855 or m["spec"] == "Monk-Brewmaster": continue
                k = "feast" if d["spell"] in FEAST else "melee"; per[(s.group, g)][k].append((t / 1000, d["original"]))
                if k == "feast": per[(s.group, g)]["feast_net"].append((t / 1000, d["damage"]))
    show("ours " + key, per, "-", "-")
