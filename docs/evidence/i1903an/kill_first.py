#!/usr/bin/env python3
"""Kill-first trash in the stored retail Den of Nalorakk Mythic+ fights, read offline from the Warcraft Logs
response cache ($RUNTIME_ROOT/cache/warcraftlogs): per enemy instance its first seen time (first cast by it or
damage on it), first damage on it, death and who damaged it in its first 3 s; per creature entry the median delay
from first seen to first party damage, the median lifetime and the median share of all party damage in the 3 s
after it appears. A kill-first creature is one the party turns on at once (delay ~0, share far above 1/pack size).

usage: kill_first.py [CODE#FIGHT ...] [--entry N] [--summon ENTRY,SUMMON_SPELL,CAST_SPELL]"""
import gzip, json, os, re, statistics, sys
from collections import defaultdict
from pathlib import Path

CACHE = Path(os.environ.get("RUNTIME_ROOT", Path.home() / "wowmidnight-runtime")) / "cache" / "warcraftlogs"
FIGHTS = ["Rq8vjW6TXLaMwYPA#1", "d1NM4LWtKX8nfkAP#15", "2G3CADVbzPkTR1YM#22", "g1yVTahJpmx7ndZk#33"]


_FILES = None


def _files():
    """(query, path) of every cached response of the stored fights, read once."""
    global _FILES
    if _FILES is None:
        _FILES = []
        codes = [r.split("#")[0] for r in FIGHTS]
        for f in CACHE.iterdir():
            with gzip.open(f) as fh:
                head = fh.read(400).decode("utf-8", "replace")
            if any(c in head for c in codes):
                _FILES.append(f)
    return _FILES


def load(code, fid):
    dmg, deaths, casts, npcs, players = {}, {}, {}, {}, {}
    for f in _files():
        try:
            d = json.loads(gzip.decompress(f.read_bytes()))
        except Exception:
            continue
        q = d.get("query", "")
        if ('"%s"' % code) not in q.replace(" ", "").replace('code:', '') and code not in q:
            continue
        if "fightIDs: [%d]" % fid not in q and "fightIDs:[%d]" % fid not in q and "events" in q:
            continue
        rep = (d.get("data") or {}).get("reportData", {}).get("report") or {}
        if "filterExpression" in q:
            continue
        if "events" in q:
            rows = (rep.get("events") or {}).get("data") or []
            key = lambda e: (e["timestamp"], e.get("type"), e.get("sourceID"), e.get("sourceInstance"), e.get("targetID"),
                             e.get("targetInstance"), e.get("abilityGameID"), e.get("amount"))
            if re.search(r"dataType: (DamageDone|DamageTaken)", q):
                for e in rows:
                    if e.get("type") == "damage":
                        dmg[key(e)] = e
            elif "dataType: Deaths" in q:
                for e in rows:
                    deaths[key(e)] = e
            elif "dataType: Casts" in q and "Enemies" in q:
                for e in rows:
                    casts[key(e)] = e
        ma = rep.get("masterData") or {}
        for a in ma.get("actors") or []:
            if a.get("type", "NPC") == "NPC" and a.get("gameID") is not None and "subType" in a or a.get("gameID"):
                if a.get("type") in (None, "NPC"):
                    npcs.setdefault(a["id"], (a.get("gameID"), a.get("name")))
            if a.get("type") == "Player" or (a.get("subType") and a.get("gameID") is None):
                players[a["id"]] = a.get("subType")
    return list(dmg.values()), list(deaths.values()), list(casts.values()), npcs, players


def analyse(ref, only=None):
    code, fid = ref.split("#")
    dmg, deaths, casts, npcs, players = load(code, int(fid))
    players = {k: v for k, v in players.items() if k not in npcs}
    unit = lambda i, n: (i, n or 0)
    seen, first_dmg, died, by_src = {}, {}, {}, defaultdict(lambda: defaultdict(int))
    for e in casts:
        u = unit(e["sourceID"], e.get("sourceInstance"))
        if e["sourceID"] in npcs:
            seen[u] = min(seen.get(u, e["timestamp"]), e["timestamp"])
    pdmg = sorted((e for e in dmg if e["targetID"] in npcs and e["sourceID"] not in npcs), key=lambda e: e["timestamp"])
    for e in pdmg:
        u = unit(e["targetID"], e.get("targetInstance"))
        seen[u] = min(seen.get(u, e["timestamp"]), e["timestamp"])
        first_dmg.setdefault(u, e["timestamp"])
    for e in deaths:
        u = unit(e["targetID"], e.get("targetInstance"))
        died.setdefault(u, e["timestamp"])
    times = [e["timestamp"] for e in pdmg]
    import bisect
    def window(t0, t1):
        a, b = bisect.bisect_left(times, t0), bisect.bisect_right(times, t1)
        return pdmg[a:b]
    t_start = min(times) if times else 0
    per = defaultdict(list)
    for u, t0 in seen.items():
        gid, name = npcs[u[0]]
        if only and gid != only:
            continue
        fd, td = first_dmg.get(u), died.get(u)
        w = window(t0, t0 + 3000)
        tot = sum((e.get("amount") or 0) + (e.get("absorbed") or 0) for e in w)
        on = [e for e in w if unit(e["targetID"], e.get("targetInstance")) == u]
        mine = sum((e.get("amount") or 0) + (e.get("absorbed") or 0) for e in on)
        others = len({unit(e["targetID"], e.get("targetInstance")) for e in w})
        srcs = sorted({players.get(e["sourceID"], "pet") for e in on})
        per[(gid, name)].append(dict(t=(t0 - t_start) / 1000, delay=None if fd is None else (fd - t0) / 1000,
                                     life=None if td is None else (td - t0) / 1000, share=mine / tot if tot else 0,
                                     targets=others, srcs=srcs))
    return per


def summons(ref, entry, summon_spell, cast_spell):
    """Per summoned instance of ENTRY: its summon (the summoner's SUMMON_SPELL cast before it is first seen), the first
    party damage on it, its death, its completed CAST_SPELL casts, and per player the share of that player's damage in
    the creature's life that went to it."""
    code, fid = ref.split("#")
    dmg, deaths, casts, npcs, players = load(code, int(fid))
    players = {k: v for k, v in players.items() if k not in npcs}
    ids = {i for i, (g, _n) in npcs.items() if g == entry}
    pdmg = sorted((e for e in dmg if e["targetID"] in npcs and e["sourceID"] not in npcs), key=lambda e: e["timestamp"])
    t_start = pdmg[0]["timestamp"]
    sums = sorted(e["timestamp"] for e in casts if e["abilityGameID"] == summon_spell and e["type"] == "cast")
    inst = defaultdict(dict)
    for e in casts:
        if e["sourceID"] in ids:
            u = inst[(e["sourceID"], e.get("sourceInstance", 0))]
            u["seen"] = min(u.get("seen", e["timestamp"]), e["timestamp"])
            if e["type"] == "cast" and e["abilityGameID"] == cast_spell:
                u.setdefault("casts", []).append(e["timestamp"])
    for e in pdmg:
        if e["targetID"] in ids:
            u = inst[(e["targetID"], e.get("targetInstance", 0))]
            u["seen"] = min(u.get("seen", e["timestamp"]), e["timestamp"])
            u.setdefault("hit", e["timestamp"])
    for e in deaths:
        if e["targetID"] in ids:
            inst[(e["targetID"], e.get("targetInstance", 0))].setdefault("died", e["timestamp"])
    rows = []
    for key, u in sorted(inst.items(), key=lambda kv: kv[1]["seen"]):
        before = [t for t in sums if t <= u["seen"] + 200 and u["seen"] - t < 5000]
        spawn = before[-1] if before else u["seen"]
        end = u.get("died", spawn + 30000)
        life = [e for e in pdmg if spawn <= e["timestamp"] <= end]
        tot, on = defaultdict(int), defaultdict(int)
        for e in life:
            a = (e.get("amount") or 0) + (e.get("absorbed") or 0)
            who = players.get(e["sourceID"], "pet")
            tot[who] += a
            if (e["targetID"], e.get("targetInstance", 0)) == key:
                on[who] += a
        rows.append(dict(t=(spawn - t_start) / 1000, hit=(u["hit"] - spawn) / 1000 if "hit" in u else None,
                         life=(u["died"] - spawn) / 1000 if "died" in u else None,
                         casts=len([c for c in u.get("casts", []) if c <= end]),
                         share={w: on[w] / tot[w] for w in tot if tot[w]}, total=sum(on.values()) / max(1, sum(tot.values())),
                         targets=len({(e["targetID"], e.get("targetInstance", 0)) for e in life})))
    return rows


def med(xs):
    xs = [x for x in xs if x is not None]
    return round(statistics.median(xs), 1) if xs else None


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if "--summon" in sys.argv:
        entry, spell, cast = (int(x) for x in sys.argv[sys.argv.index("--summon") + 1].split(","))
        lives, hits, cs = [], [], []
        for ref in FIGHTS:
            print("## %s" % ref)
            for r in summons(ref, entry, spell, cast):
                lives.append(r["life"]); hits.append(r["hit"]); cs.append(r["casts"])
                print("  t=%7.1f s  first party hit +%s s  dies +%s s  completed casts %d  share of party damage %.2f over %d targets  "
                      "per player %s" % (r["t"], None if r["hit"] is None else round(r["hit"], 1),
                                          None if r["life"] is None else round(r["life"], 1), r["casts"], r["total"], r["targets"],
                                          " ".join("%s %.2f" % (w, v) for w, v in sorted(r["share"].items()))))
        print("## pooled: %d instances, time to kill from the summon median %s s (max %s), first hit median %s s, completed casts "
              "median %s (max %d)" % (len(lives), med(lives), max(x for x in lives if x is not None), med(hits), med(cs), max(cs)))
        return
    only = int(sys.argv[sys.argv.index("--entry") + 1]) if "--entry" in sys.argv else None
    if only:
        args = [a for a in args if a != str(only)]
    for ref in args or FIGHTS:
        per = analyse(ref, only)
        print("## %s" % ref)
        if only:
            for (gid, name), rows in per.items():
                for r in sorted(rows, key=lambda r: r["t"]):
                    print("  %s %d t=%7.1f s  first party hit +%s s  dies +%s s  share of party damage 3 s %.2f (%d targets hit)  by %s"
                          % (name, gid, r["t"], r["delay"], r["life"], r["share"], r["targets"], ",".join(r["srcs"])))
            continue
        print("  entry   name                              n  delay  life  share3s  targets3s")
        for (gid, name), rows in sorted(per.items(), key=lambda kv: -(med([r["share"] * kv[1][0]["targets"] for r in kv[1]]) or 0)):
            print("  %-7s %-32s %3d %6s %5s %7.2f %6s" % (gid, name, len(rows), med([r["delay"] for r in rows]),
                  med([r["life"] for r in rows]), med([r["share"] for r in rows]), med([r["targets"] for r in rows])))


if __name__ == "__main__":
    main()
