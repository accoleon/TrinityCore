"""others.py: every stored reference run of the dungeon: while its first Spirit of Hunger lives, where each member's targeted casts go."""
from common import *
from lib import ref, RUNS
for x, lvl in sorted(RUNS.items(), key=lambda v: v[1]):
    try:
        r = ref(x); ACT, AB = r.master(); pl = r.players()
        ent = lambda a: ACT.get(a, {}).get("gameID"); own = {a: v.get("petOwner") for a, v in ACT.items() if v.get("petOwner")}
        hits = [e for e in r.events("DamageTaken", "Enemies", check=False) if ent(e.get("targetID")) == SPIRIT and own.get(e.get("sourceID"), e.get("sourceID")) in pl]
        dealer = {a for a, v in pl.items() if v["role"] not in ("tank", "healer")}
        first = next(e for e in hits if e.get("sourceID") in dealer); inst = first.get("targetInstance") or 0
        on = [e for e in hits if (e.get("targetInstance") or 0) == inst]; t0, t1 = r.fs(first["timestamp"]), r.fs(on[-1]["timestamp"])
        t1 = min(t1, t0 + 90)
        cast = [e for e in r.events("Casts", "Friendlies", check=False) if e.get("type") == "cast" and t0 <= r.fs(e["timestamp"]) <= t1]
    except Exception as err: print(x, lvl, "not readable:", repr(err)[:90]); continue
    print(f"\n{x} +{lvl}: first Spirit struck {t1-t0:.0f} s")
    for a, v in pl.items():
        dmg = C.Counter(); every = 0
        for e in on:
            if own.get(e["sourceID"], e["sourceID"]) == a and t0 <= r.fs(e["timestamp"]) <= t1: every += e.get("amount", 0) + e.get("absorbed", 0)
        T = C.Counter(ent(e.get("targetID")) for e in cast if e["sourceID"] == a and ACT.get(e.get("targetID"), {}).get("type") == "NPC")
        tot = sum(T.values()); tp = [ent(e.get("targetID")) == SPIRIT for e in cast if e["sourceID"] == a and e.get("abilityGameID") == 100780]
        if v["role"] == "healer": continue
        print(f"  {v['spec'][:26]:27}{every/1e6:6.1f}M, targeted casts {tot:3}: Spirit {T[SPIRIT]:3}, Effigy {T[EFFIGY]:2}, Tender {T[TENDER]:2}, others {tot-T[SPIRIT]-T[EFFIGY]-T[TENDER]:3}" + (f"; Tiger Palm {sum(tp)} of {len(tp)} on it" if tp else ""))
