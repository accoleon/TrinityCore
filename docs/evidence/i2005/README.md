# Quest giver on a tower floor (item 2005)

- `tower.stage`: one paladin with quest 91345 complete at (7129, -4479, 125), on guide step_order 227.
- `tower.check`: `observe i2005 check` - 5 of 5 pass (the bot is guid 95).
- `tower-events.txt`: the event rows of the walk, the turn-in and the accept.
- `RAW-WINDOWS.md`: the archived telemetry database.

The walk ends on the tower floor (z 134.63), turns in 91345 and accepts 91347 with no stop. Past that,
step_order 229 of quest 91347 fails `no_drop_source` (item 249491, gameobject 568505 has no spawn and no
loot table); item 1951 holds that quest.
