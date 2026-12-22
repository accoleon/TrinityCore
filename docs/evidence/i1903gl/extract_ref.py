#!/usr/bin/env python3
"""extract_ref.py: the stored Den of Nalorakk runs of +18..+25 up to their first contact with The Hoardmonger, as /tmp/gl/ref-<run>.pkl:
key, players {id: spec}, hits [(t, victim, spell, creature, entry, unmitigated, amount, absorbed, hp, maxhp, x, y)], casts of creatures
[(t, type, creature, entry, spell, target)], mobs {creature: [first, last, entry]}, pcasts [(t, player, spell, name, x, y, target)], heals, buffs, names {spell: name}.
Run: uv run --offline --with click --with rich --with zstandard python extract_ref.py"""
import sys, pickle, collections
from pathlib import Path
H = Path(__file__).resolve().parent; sys.path[:0] = [str(H.parent / "i1903eu"), str(H.parent / "i1903eh/readers")]
import ref_casts as RC
c = RC.mc.WclCache(RC.mc.runtime_root() / "cache" / "warcraftlogs")
KEY = {"22980036": 21, "27700909": 22, "27681167": 23, "26582959": 24, "27596246": 25, "24884139": 19, "26135323": 18, "22537757": 20}
for sel, key in KEY.items():
    r = RC.mc.resolve_ref(sel, c); act, ab = r.master(); pl = r.players(); own = r.owner()
    ev = lambda *a: list(r.events(*a, check=False)); ent = lambda i: act.get(i, {}).get("gameID") or 0
    dd = ev("DamageDone", "Friendlies"); hoard = min((r.fs(e["timestamp"]) for e in dd if ent(e.get("targetID")) == 241812), default=9e9)
    mobs = {}
    def see(i, inst, t):
        if i in pl or not ent(i) or i in own: return
        q = mobs.setdefault((i, inst or 1), [t, t, ent(i)]); q[0] = min(q[0], t); q[1] = max(q[1], t)
    hits, casts, pc, heals = [], [], [], []
    for e in dd:
        t = r.fs(e["timestamp"])
        if t < hoard: see(e.get("targetID"), e.get("targetInstance"), t)
    for e in ev("DamageTaken", "Friendlies"):
        t = r.fs(e["timestamp"])
        if t < hoard and e.get("targetID") in pl and e["type"] == "damage":
            see(e.get("sourceID"), e.get("sourceInstance"), t)
            hits.append((t, e["targetID"], e.get("abilityGameID"), (e.get("sourceID"), e.get("sourceInstance") or 1), ent(e.get("sourceID")), e.get("unmitigatedAmount") or 0, e.get("amount") or 0, e.get("absorbed") or 0, e.get("hitPoints"), e.get("maxHitPoints"), e.get("x"), e.get("y"), e.get("buffs"), e.get("hitType")))
    for e in ev("Casts", "Enemies"):
        t = r.fs(e["timestamp"])
        if t < hoard: casts.append((t, e["type"], (e.get("sourceID"), e.get("sourceInstance") or 1), ent(e.get("sourceID")), e.get("abilityGameID"), e.get("targetID")))
    for e in ev("Casts", "Friendlies"):
        t = r.fs(e["timestamp"])
        if t < hoard and e.get("sourceID") in pl and e["type"] == "cast": pc.append((t, e["sourceID"], e["abilityGameID"], ab.get(e["abilityGameID"], {}).get("name") if isinstance(ab.get(e["abilityGameID"]), dict) else ab.get(e["abilityGameID"]), e.get("x"), e.get("y"), e.get("targetID")))
    for e in ev("Healing", "Friendlies"):
        t = r.fs(e["timestamp"])
        if t < hoard and e.get("targetID") in pl: heals.append((t, e.get("sourceID"), e["targetID"], e.get("abilityGameID"), e.get("amount") or 0, e.get("overheal") or 0, e.get("absorbed") or 0, e["type"]))
    out = dict(sel=sel, key=key, hoard=hoard, players={i: p["spec"] for i, p in pl.items()}, hits=hits, casts=casts, mobs=mobs, pcasts=pc, heals=heals, names={k: (v.get("name") if isinstance(v, dict) else v) for k, v in ab.items()})
    pickle.dump(out, open(f"/tmp/gl/ref-{sel}.pkl", "wb")); print(sel, key, "hoard", round(hoard), len(hits), len(casts), len(mobs), len(pc), len(heals), flush=True)
