# Crystal points of the Prey hunts

`.prey points [zone]` runs the hunt's placement test (`PreyHuntMgr::TryPlace`) 100 times from every distinct crystal
point; `.prey point` and `.prey find` run it from any place. They need a character on each hunt map.

- `points-before.txt` / `.tsv`: 128 points, 22 bad (fewer than 15 tries, water, or height).
- `find_points.py`, `found-*.tsv`: the search for new places; `make_migration.py` merges them (a later file wins),
  `moved.tsv` lists the moved points with their zone check.
- `points-after.txt` / `.tsv`: 128 points, none bad.
- `preypoints-1378.stage`: the four characters. `hunt-lines.txt`, `hunt-events.txt`: the hunts.

A single audit run of 100 tries scatters by about 4. Points that fell under 15 in any run were moved too. Two Voidstorm
points that stayed ran at 14 once (quest 91108, mean 23) and at 15 once (91119, mean 18).

Every new place is an estimate. It is the nearest one the search found in three dimensions, with a ring spacing of about
20 yd and a 40 of 100 threshold, so a closer place can exist. All are outdoors, so a hunter can land by flight; a walking
path from the zone was not checked. The far ones: 800 yd (Zul'Aman Hard), 634 yd (Zul'Aman Nightmare), 525 yd (91119).

Hunts (quest, hunter, result):
- 91229 Nightmare, Voidstorm, from 100 yd: paladin first trap used 5 s after the start, done; mage walked 97 yd to its
  first trap, used 20 s after the start, done. No `Prey.spot.moved`. Spawn times are not logged.
- 91121 Normal, Harandar: the first staged spot (-806, 463) itself passes 0 of 100 and nothing appeared there; from the
  new crystal point the first trap was used 7 s after arrival, done. The one `Prey.spot.moved` is from the first spot.
