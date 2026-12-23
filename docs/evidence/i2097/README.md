# Harandar quest mushrooms

GM-staged check: two level 84 bots (`i2097.stage`) placed in the objective area with quest 86859 held and
empty, on the guide step that collects item 238651. The world migration
`2026_12_26_20_world_harandar_quest_chests.sql` (id `2026_12_26_17` in the check run, same content) was committed and applied (`updates` row `RELEASED`)
before the bots were staged. No other GM line was used.

Result: pass. Each bot looted 5 of the item from 5 different spawns of gameobject 508709, completed the
objective and advanced past step 82, with no `no_drop_source`, `mechanic_skip` or failed row for the quest.
Step open to 5/5: Mirel 61 s, Aldric 126 s (about 93 s of it the walk in from the start point). The moved
spawn 99911007 was used by both. The turn-in did not happen inside the window.

After the measured window, on the next guide step (order 84, quest 86860), Mirel's walk to
(-380, -1208) with z 4436 made no progress and the route stopped with `hop_failed`. Aldric opened the
same trip with the same z.

- `events.sql`, `events.txt`: the query on the event database and its output.
- `world.txt`: the `updates` row, template row and spawns read from the slice world DB.
- `dberrors.txt`: the DBErrors search for the gameobject, item and new guids.
- `RAW-WINDOWS.md`: the archived event database.
