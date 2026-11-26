# Item 1234: Den of Nalorakk follower stop points (build 7dca7da5cb)

Staging: the i1219-cohere scripts widened to 45 bots / 9 parties (`parties.sh`, `create.sh`, `level.sh`, `gear90.sh`,
`phaseB-stage.sh`, `con.sh` pointed at slice-i1234), one wave of 9 finder parties at once, QueueWithoutPlayer = 1, ended
with QueueWithoutPlayer = 0 + reload config. `stacking.py` makes the follow/stacking tallies.

Result: no run finished. Every party's guide step 2 (Sentinel of Winter) failed no_progress: the walk was cut at the
Cave Door 570512 (13 Travel.door.cut) and no guide step path row was walked - the slice's guide rows were imported from
the live DB at slice creation and carry no Den step path rows (item 1219's step-path-overrides). The follow numbers
cover the first ~25 minutes of each run (entrance, Hoardmonger, hub, pyre, dream).
