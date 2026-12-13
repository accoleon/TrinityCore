#!/usr/bin/env python3
"""Echo of Jawae (263050) melee rows of Nek'zali pulls, by whether the member is the Echo's real melee victim.

Usage: echo_melee.py <bots-events.sqlite> --encounters 1,2,3 [--label NAME]

Victim = a member with an encounter_spell row source_entry 263050, spell 0 in that encounter.
Counts, per pull and in total: Combat.timeline.deadly rows whose drivers name melee 'Echo of Jawae' (member = payload
member), timeline.defensive rows (member = payload by-guid's name via event.guid), timeline.followup rows (by = member)
with the same note, timeline.external rows (target) with the same driver, each split victim / non-victim, the
followup verdicts, and the Echo melee timeline entry rows (state added) by target.
"""
import argparse
import json
import sqlite3
from collections import Counter

ECHO = "melee 'Echo of Jawae'"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--label", default="")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    tot = Counter()
    print(f"side {a.label}")
    for enc in (int(x) for x in a.encounters.split(",")):
        opened, ended, result = db.execute("select opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
        names = {g: (n, role) for g, n, role in db.execute("select guid,name,role from encounter_player where encounter=?", (enc,))}
        victims = {names[g][0] for (g,) in db.execute(
            "select guid from encounter_spell where encounter=? and source_entry=263050 and spell=0", (enc,)) if g in names}
        deaths = db.execute("select count(*) from encounter_death where encounter=?", (enc,)).fetchone()[0]
        c = Counter()
        tank_entries = Counter()
        for t, g, typ, p in db.execute(
                "select t,guid,type,payload from event where feature='timeline' and t between ? and ? "
                "and type in ('deadly','defensive','followup','external','entry') order by id", (opened, ended)):
            d = json.loads(p)
            if typ == "entry":
                if d.get("caster_entry") == 263050 and d.get("spell") == 0 and d.get("state") == "added":
                    tgt = d["targets"].split(" share")[0]
                    if names and tgt in {n for n, _ in names.values()}:
                        tank_entries[(tgt in victims, d.get("in_range"))] += 1
                continue
            text = d.get("drivers") or d.get("note") or d.get("driver") or ""
            if ECHO not in text:
                continue
            member = d.get("member") or d.get("by") or d.get("target") or (names.get(g) or ("?",))[0]
            if typ == "followup":
                member = d.get("by")
            side = "victim" if member in victims else "non-victim"
            c[(typ, side)] += 1
            if typ == "followup":
                c[("followup_false_alarm" if d.get("false_alarm") else "followup_confirmed", side)] += 1
        tot.update(c)
        print(f" pull {enc} {result} deaths {deaths} victims {sorted(victims)} "
              + " ".join(f"{k[0]}/{k[1]}={v}" for k, v in sorted(c.items()))
              + f" | Echo melee entries (victim, in_range): {dict(tank_entries)}")
        for k, v in tank_entries.items():
            tot[("entries", k)] += v
    print(" total " + " ".join(f"{k[0]}/{k[1]}={v}" for k, v in sorted(tot.items(), key=str)))


main()
