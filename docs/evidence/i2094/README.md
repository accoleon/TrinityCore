# Rift creature spawns

GM-staged check: two level 84 bots (`i2094.stage`) placed beside the quest giver with the quest held and
empty, on the guide step that collects the quest item. The world migration
`2026_12_26_16_world_harandar_rift_creatures.sql` was committed and applied (`updates` row `RELEASED`)
before the bots were staged. No other GM line was used.

Result: both bots killed spawned rift creatures, looted 6 of the quest item, completed the objective and
turned the quest in, with no `mechanic_skip` or `step_timeout` up to the turn-in. No DBErrors line names the
three creature entries or the new guids.

- `events.sql`, `events.txt`: the query on the event database and its output.
- `RAW-WINDOWS.md`: the archived event database.
