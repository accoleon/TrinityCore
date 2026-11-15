# Item 1054: area 40 inside Mortwake's Tower strips Potion of Shrouding (79528)

Cause, case (a): a bot's z sits a few hundredths to tenths under the WMO surface it walks on. TerrainInfo::GetFullTerrainStatusForPosition
queried the vmap at the exact z: WorldModel::GetLocationInfo starts its ray at z + 0.1, and the WMO was accepted only when
z >= floor - GROUND_HEIGHT_TOLERANCE (0.05). With the floor 0.05..0.1 above z (the ray finds it, the test rejects it), or more than 0.1 above z
over the lowest WMO surface (nothing of the tower below), the position read the grid area 40. Fix: the WMO query and test use z + Z_OFFSET_FIND_HEIGHT,
the floor WorldObject::GetMapHeight / GetFloorZ use.

- probes-before-fix.txt: (-11134.5, 551.1, 51.3) floor 51.36 -> 40; 51.2 / 51.36 / 51.6 / 51.9 -> 5289. Descent removal at (-11151.00, 551.17, 69.988), floor 70.072.
- zsweep-after-fix.txt: 50 points, floor -0.45 .. +0.6 at five tower spots: botArea 5289 at every one.
- probes-after-fix-exit.txt: outside the doorstep (x > -11116) stays 40.
- descent-events.txt: before - 3 Mercenary engages on the stairs/ground floor and 4 deaths after the credit; after - no engage, no death, turn-in 10:10:28.
- acceptance.check: one mode-2 removal for Phillip in the boot, at (-11097.36, 589.39, 36.721) area 40, outside.
