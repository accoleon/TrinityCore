# Item 1234: Den of Nalorakk follower stop points (build 7dca7da5cb)

Staging: the i1219-cohere scripts widened to 45 bots / 9 parties (`parties.sh`, `create.sh`, `level.sh`, `gear90.sh`,
`phaseB-stage.sh`, `con.sh` pointed at slice-i1234), one wave of 9 finder parties at once, QueueWithoutPlayer = 1, ended
with QueueWithoutPlayer = 0 + reload config. `stacking.py` makes the follow/stacking tallies.

Result: no run finished. Every party's guide step 2 (Sentinel of Winter) failed no_progress: the walk was cut at the
Cave Door 570512 (13 Travel.door.cut) and no guide step path row was walked - the slice's guide rows were imported from
the live DB at slice creation and carry no Den step path rows (item 1219's step-path-overrides). The follow numbers
cover the first ~25 minutes of each run (entrance, Hoardmonger, hub, pyre, dream).

## Wave 2 (build fa1b35a15f, guides imported into the slice DB)

8 of 9 runs finished 3/3 (1413-1588 s), path rows walked in every one; instance 9 failed the Hoardmonger gate (5 of 6
offerings, `Group.gate.failed reason=timeout`). The three hub-pyre stragglers (Cohealb/c/i) remain: the first gather's
Refreshment Table take (`Group.run.conjure result=no_item`, retried every 10 s, `ConjureOwnsMovement`) walks them back to the
table while the tank uses the pyre. A new standing spot at (4234.3,-5546.4): every walk south is refused below_ground
(the path from there is 36 yd long and its segment 1 runs 4 yd under the ground), 128 unstick rows, three walk-hold gave_ups.

## Wave 3 (build 029fa7fba5)

Stop-follow walks plan the corridor's straight path first (`BotSteer::MoveTo` straightPath, interior points lifted by
`LiftSnappedPathPoints`); the first gather's take ends once the tank left the gather and a `no_item` take is not retried.
9 of 9 runs finished 3/3 in 1363-1454 s, 0 gave_up, 0 unstick, 0 out-of-combat holds over 30 s, 45 of 45 link 11
crossings. Left: 24 follow_stop `straight` legs refused below_ground near (4235,-5545), where the leg's end point (the
stop's polygon height) was itself snapped to the floor below (end z 46.2); the follower walked another leg each time.
