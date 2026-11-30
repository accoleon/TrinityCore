# Item 1304: tank stopped under the Den of Nalorakk bridge deck falls into the pit

Slice slice-i1304, one finder party (`party.sh`, `create.sh create|level|gear`, `con.sh`): Protection Warrior Cotanka,
Holy Paladin Coheala, three Frost Mages; slice bots.conf `Bot.AutoLogin.Min = 0`, `Bot.Dungeon.QueueWithoutPlayer = 1`,
`Bot.Dungeon.DungeonId = 3051`; `stage.check` was the clean-state gate before the queue.

## Cause of the dip (`widepath-before-4ea3867.txt`, `widepath-after-crossing-fix.txt`)

`.bots widepath Cotanka 4250.6 -5603.9 71.55` from (4240.20, -5534.10, 61.59): point p4 (4237.63, -5546.67) is a
corridor crossing vertex at z 59.18 while the detail surface there is 61.99 and the deck collision 61.60. Detour's
appendPortals lerps a crossing between the portal's two coarse polygon vertices; the fills between crossings already
read getPolyHeight. BuildSurfacePath (probe from line + 2.0) and GroundSnapZ (cap line + 1.5) cannot reach 61.60 from
59.18, so the surface line keeps the sag: walk max_below 2.42 (round 5's 2.43). With crossings taking the entered
polygon's detail height (closestPointOnPoly): p4 61.99, surface s14 61.60, max_below 0.06.

## Staged (0543cedd38): `stage-deck.py`, `accept-rows.txt`, `accept.check`

- run 1: placed while the party was pulling the packs at the deck's north end; the tank chased out of combat (not a case).
- run 2: tank placed at (4237.6, -5546.6, 59.4) out of combat: `Travel.steer.lift` 42 s later (caller dungeon_gate,
  surface_z 61.63, mesh_z 62.04, instead_of hover, ground_z 46.55), then a wide_path leg along the deck (max_below 0.05).
- `.bots moveto Cotanka 4250.6 -5603.9 71.55 120 steer` from (4240.2, -5534.1, 61.6): arrived (4248.36, -5599.47,
  70.40), 41 samples, below_ground 0.
- `.bots moveto Cotanka 4583.03 -5180.92 52.47 120 steer` from the same spot: wide_path legs across the bridge south
  (max_below 0.44, 0, 0, 0.06), at (4330.2, -5583.6, 78.9) after 25 s.
- whole boot: 0 Travel.steer.fall, 0 Travel.fall.landed, 1 Travel.steer.lift.
