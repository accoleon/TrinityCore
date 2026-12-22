#!/usr/bin/env python3
"""The Hoardmonger's second Ravenous Bellow, per member: health when it lands, the hit before and after mitigation, the
absorbed part, and what hit the member between the first bellow's end and the second. Ours from a bots-events database,
the reference from Warcraft Logs damage-taken events with resources (`tools/lib/wcl.py`, cached).

usage: second_bellow.py ours DB RUN_ID [RUN_ID...]
       second_bellow.py ref EVENTS_JSON          (`wcl-ref events 3207 --difficulty m+ --kills 10 --keystone 24
                                                   --ability 1234681,1234734 --limit 0 --json`: the kills and their pull times)
Every row: party/kill, member, bellow number, health before the hit, maximum, unmitigated hit, mitigated share, absorbed,
health lost, damage of Spoiled Supplies in the 20 s before, all health lost in the 20 s before, dead or alive after.
"""
import collections
import json
import os
import sqlite3
import statistics as st
import sys

BELLOW, SPOILED, BOSS = 1234681, 1234734, 241812
TANKS = {"Druid-Guardian", "Monk-Brewmaster", "Warrior-Protection", "Paladin-Protection", "DeathKnight-Blood", "DemonHunter-Vengeance"}


def report(rows, title):
    """rows: dict(kill, member, tank, n, hp, max, raw, mit, absorbed, lost, spoiled, before, dead)"""
    print(f"## {title}")
    for n in (1, 2, 3):
        for who, sel in (("members but the tank", False), ("tank", True)):
            r = [x for x in rows if x["n"] == n and x["tank"] == sel]
            if not r:
                continue
            med = lambda k: st.median(x[k] for x in r if x[k] is not None) if any(x[k] is not None for x in r) else float("nan")
            pct = [100 * x["hp"] / x["max"] for x in r if x["max"]]
            print(f"bellow {n} {who:22s} n {len(r):3d} | health before {st.median(pct) if pct else float('nan'):5.1f}% (min {min(pct, default=0):5.1f}) of max {med('max') / 1e3:6.0f}k"
                  f" | unmitigated {med('raw') / 1e3:6.0f}k mitigated {100 * med('mit'):4.1f}% absorbed mean {st.mean(x['absorbed'] for x in r) / 1e3:4.0f}k"
                  f" | lost {med('lost') / 1e3:5.0f}k | after mitigation {st.median(x['lost'] + x['absorbed'] for x in r) / 1e3:5.0f}k"
                  f" | before, 20 s: Spoiled Supplies {st.mean(x['spoiled'] for x in r) / 1e3:4.0f}k hits {st.mean(x['spoiled_hits'] for x in r):.2f}, all {st.mean(x['before'] for x in r) / 1e3:5.0f}k"
                  f" | die {sum(x['dead'] for x in r)}")
    print("\nsecond bellow, by source of the health lost in the 20 s before (mean per member but the tank):")
    second = [x for x in rows if x["n"] == 2 and not x["tank"]]
    by = collections.Counter()
    for x in second:
        by.update(x["sources"])
    for k, v in by.most_common(10):
        print(f"  {v / max(len(second), 1) / 1e3:7.1f}k  {k}")
    print("\nsecond bellow, each member:")
    for x in rows:
        if x["n"] == 2:
            print(f"  {x['kill']:24s} {x['member']:26s} {x['t']:5.1f}s hp {x['hp'] / 1e3:5.0f}k/{x['max'] / 1e3:5.0f}k ({100 * x['hp'] / max(x['max'], 1):5.1f}%) "
                  f"raw {(x['raw'] or 0) / 1e3:5.0f}k after {(x['lost'] + x['absorbed']) / 1e3:5.0f}k abs {x['absorbed'] / 1e3:4.0f}k spoiled {x['spoiled'] / 1e3:4.0f}k "
                  f"before {x['before'] / 1e3:5.0f}k {'DEAD' if x['dead'] else ''} {x.get('note', '')}")


def collect(kill, hits, casts, notes=None):
    """hits: (t s, member, tank, spell, name, hp_before, max, raw, after_mitigation, absorbed, lost, dead)"""
    out = []
    for n, c in enumerate(casts[:3], 1):
        for h in hits:
            if h[3] != BELLOW or not (c - 0.3 <= h[0] <= c + 0.35):
                continue
            prev = [q for q in hits if q[1] == h[1] and c - 20 <= q[0] < c - 0.3]
            src = collections.Counter()
            for q in prev:
                src[q[4]] += q[10]
            sp = [q for q in prev if q[3] == SPOILED and q[10] + q[9] > 0]
            out.append(dict(kill=kill, member=h[1], tank=h[2], n=n, t=h[0], hp=h[5], max=h[6], raw=h[7], mit=(1 - h[8] / h[7]) if h[7] else None,
                            absorbed=h[9], lost=h[10], dead=h[11], spoiled=sum(q[10] + q[9] for q in sp), spoiled_hits=len(sp),
                            before=sum(q[10] for q in prev), sources=src, note=(notes or {}).get((h[1], n), "")))
    return out


def ours(db, runs):
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    names = dict(con.execute("select guid, name from bot"))
    rows, seen = [], set()
    for run in runs:
        for enc, o, e in con.execute("select id, opened_ms, ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
            guids = {g: r for g, r in con.execute("select guid, role from encounter_player where encounter=?", (enc,))}
            if not guids:
                continue
            party = f"r{run}{names[next(iter(guids))][-2:]}"
            if party in seen:
                continue
            seen.add(party)
            hits = []
            for g, t, pl in con.execute(f"select guid, t, payload from event where run_id=? and type='taken' and t between ? and ? and guid in ({','.join(map(str, guids))}) order by t", (run, o, e)):
                p = json.loads(pl)
                absorbed, lost = p.get("absorbed", 0), p.get("health_removed", p.get("damage", 0))
                hits.append(((t - o) / 1000, names[g], (guids[g] or "").lower() == "tank", p.get("spell"), f"{p.get('source')}: {p.get('spell')}",
                             p.get("hp", 0) + lost - (p.get("overkill", 0) or 0), p.get("max_hp", 0), p.get("original"), p.get("damage", 0) + absorbed, absorbed, lost,
                             bool(p.get("killed"))))
            casts = []
            for h in hits:      # the cast's hits: over five times a tick
                if h[3] == BELLOW and (h[8] or 0) > 200000 and (not casts or h[0] - casts[-1] > 20):
                    casts.append(h[0])
            rows += collect(party, hits, casts)
    report(rows, f"ours {os.path.basename(db)} run {' '.join(map(str, runs))}: first pulls {len({r['kill'] for r in rows})}")


def ref(path):
    root = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
    sys.path.insert(0, f"{root}/tools/lib")
    import wcl
    w = wcl.GuardedWcl(os.path.join(root, "../wowmidnight-runtime/cache/warcraftlogs"))
    rows = []
    for kill in json.load(open(path))["kills"]:
        code, fight = kill["report"], int(kill["fight"])
        res = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type subType } abilities { gameID name } } } } }' % (code, fight))["reportData"]["report"]
        names = {a["id"]: a for a in res["masterData"]["actors"]}
        abil = {a["gameID"]: a["name"] for a in res["masterData"]["abilities"]}
        start = wcl.boss_window(w, code, fight, wcl.boss_of(3207)[0])[0]
        q = ('{ reportData { report(code: "%s") { events(dataType: DamageTaken, hostilityType: Friendlies, fightIDs: [%d], startTime: %d, endTime: %d, '
             'includeResources: true, limit: 10000) { data nextPageTimestamp } } } }')
        ev, at, end = [], start, start + 100000
        while at:
            page = w.query(q % (code, fight, at, end))["reportData"]["report"]["events"]
            ev += page["data"]
            at = page["nextPageTimestamp"]
        spec = {}
        info = w.query('{ reportData { report(code: "%s") { events(dataType: CombatantInfo, fightIDs: [%d], limit: 100) { data } } } }' % (code, fight))
        for c in info["reportData"]["report"]["events"]["data"]:
            spec[c["sourceID"]] = c.get("specID")
        tank_ids = {104, 268, 73, 66, 250, 581}
        hits = []
        for x in ev:
            a = names.get(x.get("targetID"), {})
            if x["type"] != "damage" or a.get("type") != "Player":
                continue
            lost, absorbed = x.get("amount", 0), x.get("absorbed", 0) or 0
            # hitPoints is the target's health after the hit
            after = x.get("hitPoints")
            hp = (after + lost) if after is not None and x.get("resourceActor") == 2 else 0
            src = names.get(x.get("sourceID"), {}).get("name", "?")
            hits.append(((x["timestamp"] - start) / 1000, f"{a.get('subType')}#{x['targetID']}", spec.get(x["targetID"]) in tank_ids, x["abilityGameID"],
                         f"{src}: {abil.get(x['abilityGameID'])}", hp, x.get("maxHitPoints", 0) if hp else 0, x.get("unmitigatedAmount"), lost + absorbed, absorbed, lost,
                         after == 0))
        casts = [c["t_s"] for c in kill["events"] if c["type"] == "cast" and c["ability"] == BELLOW]
        rows += collect(f"{code[:8]}#{fight}", hits, casts)
    report(rows, f"reference +24, {len({r['kill'] for r in rows})} kills")


if __name__ == "__main__":
    if sys.argv[1] == "ours":
        ours(sys.argv[2], [int(x) for x in sys.argv[3:]])
    else:
        ref(sys.argv[2])
