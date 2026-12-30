#!/usr/bin/env python3
"""Turn-ins of the three quests, and per bot the seconds after its goal was set, from a bots-events database."""
import sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
start = dict(c.execute("select guid, max(t) from event_row where feature='selection' and type='goal_set' group by guid"))
for guid, t, quest in c.execute("select guid, t, json_extract(payload,'$.quest') q from event_row where feature='quest' and type='turned_in'"
                                " and q in (86656,89206,83275) order by guid, t"):
    print(f"{names.get(guid, guid)}\t{quest}\t{(t - start[guid]) / 1000:.0f} s")
