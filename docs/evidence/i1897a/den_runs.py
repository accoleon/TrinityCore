#!/usr/bin/env python3
"""Per Den of Nalorakk party (the bot name's copy suffix): run end, boss kills, deaths, interrupts landed, resurrects.

usage: den_runs.py <label> <sqlite> [<label> <sqlite> ...]
A party is the five stage bots of i1877a/den.stage (Vorgufen, Baehelk, Flodim, Brachorhou, Kriadrar) with one suffix ('' for the
unsuffixed copy). interrupts = Combat.rotation.interrupt_outcome result=interrupted by the party's bots;
resurrects = Combat.rotation.resurrect what=raised; deaths and wipes = the run end row's counts; boss kills = encounter rows on map 2825 with result kill that
the party's bots played in.
"""
import json, sqlite3, sys

BASE = ("Vorgufen", "Baehelk", "Flodim", "Brachorhou", "Kriadrar")
print("side\tparty\tended_by\tseconds\tpulls\tkilled\tbosses_killed\tboss_kill_s\tdeaths\twipes\tinterrupts_landed\tkicks\tresurrects")
args = sys.argv[1:]
for i in range(0, len(args), 2):
    label, path = args[i], args[i + 1]
    con = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    parties = {}
    for guid, name in con.execute("SELECT guid, name FROM bot"):
        for b in BASE:
            if name.startswith(b):
                parties.setdefault(name[len(b):], []).append(guid)
    for suffix, guids in sorted(parties.items()):
        if len(guids) != 5:
            continue
        q = ",".join(str(g) for g in guids)
        ints = con.execute(f"SELECT count(*) FROM event WHERE guid IN ({q}) AND subsystem='Combat' AND feature='rotation' "
                           "AND type='interrupt_outcome' AND json_extract(payload,'$.result')='interrupted'").fetchone()[0]
        kicks = con.execute(f"SELECT count(*) FROM event WHERE guid IN ({q}) AND subsystem='Combat' AND feature='rotation' "
                            "AND type='interrupt' AND json_extract(payload,'$.what')='kick'").fetchone()[0]
        res = con.execute(f"SELECT count(*) FROM event WHERE guid IN ({q}) AND subsystem='Combat' AND feature='rotation' "
                          "AND type='resurrect' AND json_extract(payload,'$.what')='raised'").fetchone()[0]
        end = con.execute(f"SELECT payload FROM event WHERE guid IN ({q}) AND subsystem='Group' AND feature='run' AND type='end' "
                          "ORDER BY t DESC LIMIT 1").fetchone()
        e = json.loads(end[0]) if end else {}
        enc = con.execute(f"SELECT DISTINCT e.id, e.result, e.ended_ms - e.opened_ms, (SELECT sum(deaths) FROM encounter_player x "
                          f"WHERE x.encounter = e.id AND x.guid IN ({q})) FROM encounter e JOIN encounter_player p "
                          f"ON p.encounter = e.id WHERE p.guid IN ({q}) AND e.map = 2825").fetchall()
        kills = [r for r in enc if r[1] == "kill"]
        print(f"{label}\t{suffix or '-'}\t{e.get('ended_by', '-')}\t{e.get('seconds', '-')}\t{e.get('pulls', '-')}\t{e.get('killed', '-')}"
              f"\t{len(kills)}\t{'/'.join(str(round((r[2] or 0) / 1000)) for r in kills)}\t{e.get('deaths', '-')}\t{e.get('wipes', '-')}"
              f"\t{ints}\t{kicks}\t{res}")
