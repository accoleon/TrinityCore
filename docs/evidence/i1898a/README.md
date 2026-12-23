# Item 1898: the walk hop to the pass at map 0 (-5613, -2271)

Stage: pass.stage (20 dwarf priests, 20 gnome mages, from their own start places). Baseline: the three base databases of
docs/evidence/i1874a (perf-load.stage, the same 40 bots among others).

| | base (i1874c / e / f) | build 4db78c263e1 |
|---|---|---|
| hop floor (`z_used` at hop_open) | 459.1 terrain (`grid`) | 423.9 (`mesh_floor`), 40 of 40 |
| priests stalled at the hop | 4 / 7 / 5 of 20 | 0 of 20 (67-74 s) |
| mages stalled at the hop | 20 / 20 / 20 of 20 | 0 of 20 (122-129 s) |
| landings on the terrain over the pass (z 459) | every stalled bot | 0 |
| flights launched per bot to that point | 1 | 1 |

The next hop (-5655.6, -2567.5) arrived for 40 of 40; first trips: 39 arrived, 1 mage left its trip by a teleport at hop 12.
Not covered: TryFlyTo's flight to another floor than the finished leg's did not run in this wave, since no bot landed on the
wrong floor.
Still failing, another cause: the second trip's walk to (-8309, 336) in Stormwind (z given 111), 10 of 20 priests.
