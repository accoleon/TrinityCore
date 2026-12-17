#!/usr/bin/env python3
"""Per Twin Fangs pull (DungeonEncounter 3421): Vile Flood 1294605 damage taken per raid member and players hit over the
first flood (168.5-190 s), the ticks per victim, and the pull's deaths. Damage = damage + absorbed of the bots' `taken`
events. Usage: flood_window.py <bots-events.sqlite> --encounters 1,2,... [--json out.json]"""
import argparse, json, sqlite3, collections, statistics as st

FLOOD = 1294605
LO, HI = 168500, 190000


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db"); ap.add_argument("--encounters", required=True); ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    out = []
    for n in [int(x) for x in a.encounters.split(",")]:
        eid, inst, o, e, res, size = con.execute("select encounter_id, instance_id, opened_ms, ended_ms, result, group_size from encounter where id=?", (n,)).fetchone()
        names = dict(con.execute("select guid, name from encounter_player where encounter=?", (n,)).fetchall())
        deaths = [(round((t - o) / 1000, 1), names.get(g, g), sp, k) for g, t, sp, k in
                  con.execute("select guid, t_ms, spell, killer_name from encounter_death where encounter=? order by t_ms", (n,))]
        per, ticks = collections.Counter(), collections.Counter()
        for g, t, p in con.execute("select v.guid, v.t, v.payload from event v join encounter_player p on p.guid=v.guid and p.encounter=? "
                                   "where v.t between ? and ? and v.type='taken'", (n, o + LO, min(e, o + HI))):
            d = json.loads(p)
            if d.get("spell") == FLOOD:
                per[g] += d.get("damage", 0) + d.get("absorbed", 0); ticks[g] += 1
        nplayers = len(names) or size
        row = {"encounter": n, "instance": inst, "result": res, "kill_s": round((e - o) / 1000, 1), "reached_flood": e - o >= HI,
               "players": nplayers, "deaths": deaths, "flood_deaths": [d for d in deaths if d[2] == FLOOD],
               "flood_per_player": sum(per.values()) / nplayers, "flood_victims": len(per), "flood_total": sum(per.values()),
               "ticks_per_victim": st.median(ticks.values()) if ticks else 0, "max_ticks": max(ticks.values(), default=0)}
        out.append(row)
        print(f"== encounter {n} (instance {inst}) {res} {row['kill_s']} s, past 190 s: {row['reached_flood']}, players {nplayers}; "
              f"Vile Flood per raid member {row['flood_per_player']:.0f}, victims {len(per)}, ticks per victim median {row['ticks_per_victim']} max {row['max_ticks']}; "
              f"deaths {len(deaths)}: " + "; ".join(f"{t} s {who} by {sp} ({k})" for t, who, sp, k in deaths))
    r = [x for x in out if x["reached_flood"]]
    if r:
        print(f"pooled ({len(r)} pulls past 190 s): Vile Flood per raid member median {st.median(x['flood_per_player'] for x in r):.0f} "
              f"worst {max(x['flood_per_player'] for x in r):.0f}; victims median {st.median(x['flood_victims'] for x in r)}; "
              f"deaths {sum(len(x['deaths']) for x in r)} (Vile Flood {sum(len(x['flood_deaths']) for x in r)}); kill median {st.median(x['kill_s'] for x in r)} s")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


main()
