#!/usr/bin/env python3
"""The Hoardmonger: per party's first pull, the bellow landings, the defensive and raid cooldown casts (s from the pull) and
the deaths by bellow.

usage: defs.py DB RUN_ID
"""
import sqlite3
import sys

SPELLS = {97462: "Rallying Cry", 98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 61336: "Survival Instincts",
          22812: "Barkskin", 118038: "Die by the Sword", 1966: "Feint", 5277: "Evasion", 31224: "Cloak of Shadows",
          184364: "Enraged Regeneration", 108271: "Astral Shift", 115203: "Fortifying Brew"}
BELLOW = 1234681


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    names = dict(con.execute("select guid, name from bot"))
    seen = set()
    for enc_id, opened, ended, result in con.execute(
            "select id, opened_ms, ended_ms, result from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        rows = con.execute("select guid, t, payload from event where run_id=? and t between ? and ? and type in ('cast','cast_verified','cast_unverified','taken')",
                           (run, opened, ended)).fetchall()
        import json
        party = None
        bellows, casts = [], []
        guids = {g for g, _ in con.execute("select guid, count(*) from encounter_player where encounter=? group by guid", (enc_id,))} \
            if con.execute("select name from sqlite_master where name='encounter_player'").fetchone() else set()
        for guid, t, payload in rows:
            if guids and guid not in guids:
                continue
            p = json.loads(payload)
            if p.get("spell") == BELLOW and "source_entry" in p and p.get("outcome") != "immune":
                s = round((t - opened) / 1000)
                if not bellows or s - bellows[-1] > 20:
                    bellows.append(s)
            elif p.get("spell") in SPELLS and "source_entry" not in p:
                c = (round((t - opened) / 1000, 1), names.get(guid, guid), SPELLS[p["spell"]])
                if not any(o[1] == c[1] and o[2] == c[2] and abs(o[0] - c[0]) < 3 for o in casts):
                    casts.append(c)
        member = next(iter(guids), None)
        party = names.get(member, "?")[-2:] if member else "?"
        if party in seen:
            continue
        seen.add(party)
        deaths = con.execute("select t_ms, spell from encounter_death where encounter=?", (enc_id,)).fetchall()
        per_bellow = {}
        for t, spell in deaths:
            if spell == BELLOW:
                s = (t - opened) / 1000
                b = min(bellows, key=lambda x: abs(x - s)) if bellows else -1
                per_bellow[b] = per_bellow.get(b, 0) + 1
        print(f"## party {party} encounter {enc_id} {result} {(ended - opened) / 1000:.1f} s; bellows at {bellows}; deaths {len(deaths)}, "
              f"bellow deaths per bellow {dict(sorted(per_bellow.items()))}")
        for c in sorted(casts):
            print(f"  {c[0]:6.1f} {c[1]:14} {c[2]}")


main()
