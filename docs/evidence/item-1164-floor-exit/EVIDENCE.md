# Item 1164: a bot on an indoor floor with no navmesh polygon under it

Slice `slice-i1164`, build `d19ba5eb73bd` (events run 14). Raw rows: `events.txt`, produced by `events.sql`
against the slice's `bots-events.sqlite`.

## Finding

- The Lion's Rest hall in Stormwind (wmo root 5754, group 27400) has a floor at z 115.5 with no polygon; the nearest
  polygon is the hall floor at z 98.2, 17.5 yd below. Every navmesh path starts there (FARFROMPOLY_START) and the walk
  validator refuses it below_ground; the flight leg refuses a start inside a building; no mount is allowed indoors.
- Under the floor, a ledge runs round the hall at z 103.8-105.6 with no polygon of its own, or one polygon walled in at
  knee height (`(-8789.3, 848.5, 106.9)`). The hall floor (z 97.6) is a navmesh that reaches the street.

## Change

`BotSteer::MoveTo`: when every candidate is refused and the bot stands off the navmesh (no polygon within 3 yd x 2.5 yd)
or on a scrap of it (fewer than 6 polygons within 20 yd of navmesh walk), `PlanFloorExit` walks the floor along 16
bearings and launches the first point on a usable navmesh, or a drop of at most 12 yd off a ledge whose landing is on
the navmesh or 2 yd nearer a polygon (never on a scrap). `Travel.steer.floor_exit` reports each plan.

A walk escape launches only a path whose every segment climbs or drops no steeper than tan 50 degrees plus 1 yd.

## Results

| case | bot | start | rows | outcome |
|---|---|---|---|---|
| 1 step 18 (66589) | Halsey | (-8774.58, 838.34, 115.49) | floor_exit 20974 drop 8.5 yd to (-8790.2, 850.9, 104.8); 21021 drop 3.0 yd to (-8780.0, 863.3, 100.3) on the navmesh | gossip 21548 entry 189767 credited; objective 21550 66589/429652 0->1 |
| 2 step 17 (72240) | Fanley | (-8746, 838, 99) | no floor_exit | gossip 21581 entry 198401; objective 21586 431790 (198373) 0->1 |
| 3 step 17 from Stormwind Keep | Fanley | (-8308.23, 333.90, 155.43) | no floor_exit; flight 22299 covered_exit from (-8431.4, 323.2, 145.1) | gossip 22408 entry 198401; objective 22410 |
| pool bot | Kevyn | the pit (-8789.3, 848.5, 106.9), stuck there and at z 115.5 since runs 3 and 5 (6176, 9478 hop_failed) | floor_exit 19826 (run 13) drop 9.0 yd at -66 degrees onto the hall floor | walked out and flew to the harbor |

Run 14: no hop_failed, route_stopped or park for Halsey or Fanley. Agdem (Dwarf Starter step 94) and Vpdkrunf (Death
Knight Starter step 36) fail hop_failed in every run of the slice, the baseline `a62bd42228b3` (run 5) included.

## Not run

Defect (a)'s entry (the walk escape climbing to the old Dervishian spawn at z 151.9) was not replayed: the spawn moved
to the harbor. Its direct path from the hall floor, `bots navpath Halsey -8776.41 838.31 151.91` from (-8774.0, 839.0,
98.6), is `type=4 points=3 polys=1 ... p1=(-8770.9,841.5,98.5) pl=(-8776.4,838.3,151.9)`: an INCOMPLETE path whose
last segment rises 53 yd from the start polygon's corner to the roof polygon.
