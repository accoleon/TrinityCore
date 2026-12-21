#!/usr/bin/env python3
"""Seed rows of characters.bot_gather_incoming from a reference Warcraft Logs fight (the cached pages mplus-compare reads).

Per hostile source entry (its game id; a summon's damage counts to its summoner's entry when the log names one): the damage
it dealt the tank and the other players (DamageTaken/Friendlies, amount + absorbed: after armor, before absorbs), over its
creature-seconds (each instance from its first event, dealt or taken, to its death or last event). Rate = damage / creature-s.

usage: seed_incoming.py CODE#FIGHT KEY_LEVEL [--sql]
"""
import importlib.machinery, importlib.util, os, sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight"))
loader = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare"))
spec = importlib.util.spec_from_loader("mpc", loader)
mpc = importlib.util.module_from_spec(spec)
sys.path.insert(0, str(ROOT / "tools/lib"))
loader.exec_module(mpc)


def main():
    sel, key = sys.argv[1], int(sys.argv[2])
    sql = "--sql" in sys.argv
    cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
    ref = mpc.resolve_ref(sel, cache)
    actors, _ = ref.master()
    players = ref.players()
    tanks = {a for a, p in players.items() if p["role"] == "tank"}
    taken = ref.events("DamageTaken", "Friendlies", check=False)
    done = ref.events("DamageDone", "Friendlies", check=False)
    deaths = ref.events("Deaths", "Enemies", check=False)

    def entry(aid):
        a = actors.get(aid) or {}
        owner = a.get("petOwner")
        if owner and owner in actors and actors[owner].get("type") == "NPC":
            a = actors[owner]
        return a.get("gameID"), a.get("name", "?")

    span = {}
    def touch(aid, inst, ts):
        if aid is None or aid in players:
            return
        k = (aid, inst or 0)
        lo, hi = span.get(k, (ts, ts))
        span[k] = (min(lo, ts), max(hi, ts))
    for e in taken:
        touch(e.get("sourceID"), e.get("sourceInstance"), e["timestamp"])
    for e in done:
        touch(e.get("targetID"), e.get("targetInstance"), e["timestamp"])
    died = {}
    for e in deaths:
        died[(e.get("targetID"), e.get("targetInstance") or 0)] = e["timestamp"]
    secs = defaultdict(float)
    names = {}
    for (aid, inst), (lo, hi) in span.items():
        gid, name = entry(aid)
        if not gid or (actors.get(aid) or {}).get("type") not in ("NPC", "Pet"):
            continue
        hi = died.get((aid, inst), hi)
        if (actors.get(aid) or {}).get("petOwner"):
            continue      # a summon's seconds are not its summoner's creature-seconds
        secs[gid] += max(1.0, (hi - lo) / 1000.0)
        names[gid] = name
    dmg = defaultdict(lambda: [0.0, 0.0])
    for e in taken:
        gid, name = entry(e.get("sourceID"))
        if not gid or e.get("sourceID") in players:
            continue
        names.setdefault(gid, name)
        amt = (e.get("amount") or 0) + (e.get("absorbed") or 0)
        dmg[gid][0 if e.get("targetID") in tanks else 1] += amt
    rows = []
    for gid in sorted(dmg, key=lambda g: -(dmg[g][0] + dmg[g][1])):
        s = secs.get(gid, 0.0)
        if s < 5.0:
            continue
        rows.append((gid, names[gid], s, dmg[gid][0] / s, dmg[gid][1] / s))
    if sql:
        print(f"-- {sel} +{key}: per source entry, damage a creature-second (tank, the other players), creature-seconds")
        for gid, name, s, t, o in rows:
            print(f"REPLACE INTO `bot_gather_incoming` (`entry`,`key_level`,`tank_dps`,`other_dps`,`weight_s`,`source`) VALUES "
                  f"({gid},{key},{t:.0f},{o:.0f},{min(s, 60.0):.0f},'wcl:{sel}'); -- {name}, {s:.0f} creature-s")
    else:
        print("| entry | name | creature-s | tank /s | others /s |")
        print("|---|---|---|---|---|")
        for gid, name, s, t, o in rows:
            print(f"| {gid} | {name} | {s:.0f} | {t/1000:.1f}k | {o/1000:.1f}k |")


if __name__ == "__main__":
    main()
