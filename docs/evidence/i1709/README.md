# Vashnik the Malignant (DungeonEncounter 3455), raid finder wing 3317: reaching the boss and the kill time

Slice `i1709`, on `bots` with item 1702's encounter policies. Rosters are the `wing1-sj` retail-median loadouts
(Hero track) under fresh suffixes, three raid finder groups at once (`Bot.Raid.PartiesPerWing = 3`), wing 3317
(Entombed Sentinels, then Vashnik).

## Kills (Warcraft Logs raid finder median 176.8 s, target 221 s)

| boot | roster | encounter | kill | deaths | note |
|---|---|---|---|---|---|
| 4 | vi | 11 | 186.6 s | 0 | acceptance |
| 4 | vg | 12 | 188.8 s | 0 | acceptance |
| 4 | vh | 13 | 187.7 s | 0 | acceptance |
| 3 | ve | 6 | 178.6 s | 0 | before the venom fix; the venoms happened to rise on the floor |
| 3 | vd | 5 | 642.8 s | 0 | before the venom fix: a Clotting Venom rose at z 0 under the chamber and kept the raid's priority mark |

Acceptance median: 187.7 s, no wipes (`acceptance.check`, result in `acceptance-result.txt`).

## Route defects found and fixed

1. The Deadly Venom crossing at (673, -405): the walk hold stopped the leader in the liquid and the step-out
   turned it back (`BotDungeonMgr::HoldAnchor`). After the fix each leader crosses once
   (`vashnik-route-liquid-after-fix.txt`).
2. Venomfang Infuser 99401842 (Bubbling Magma 398541, 20 yd) on the ramp at (430.8, -541.8, 529.9): out of the
   leader's sight it headed no walk-clear pull, the walk and the hazard step-out alternated, and the Vashnik step
   gave up (vb, vc). The walk clear now takes an out-of-sight creature whose harmful aura covers the puller's ground;
   boot 4 pulls it as `walk_clear`.
3. After a given-up step the route fallback walked the instance's authored rows (the entrance, Nek'zali, Breath of
   Ula'tek's wing-1 point) - the walk on which item 1702's pc roster fell to z 0. A guided run whose guide ended now
   walks to the instance's remaining engageable boss first (not exercised in boot 4: no step gave up).
4. A fight carried va's leader onto a closed navmesh island at (789.3, -262.7); a closed island planned drops only.
   The floor exit now walks across the seam to navmesh that reaches the target (not exercised in boot 4: no leader
   reached the island).

`vashnik-route-island-and-infuser-boot2.txt` holds the rows of defects 2 and 4.

## Encounter defect found and fixed

Imbibe raised each venom 18 yd from Vashnik's home with `UpdateAllowedPositionZ`; on a bearing where the
chamber's floor ends short of 18 yd that put the venom on the ground under the map (z 0). The venoms now rise on
the chamber floor, nearer the boss on such a bearing, and a priority mark skips an add off the boss's floor
(`vashnik-venom-under-map-vd.txt`). Boot 4: no venom below z 100.

## Files

| file | what it is |
|---|---|
| `wing-va.stage` ... `wing-vi.stage`, `release-*.stage` | the rosters (one fresh suffix per pull) and the releases of the previous ones |
| `pull-3455-vg/vh/vi.txt/json` | the acceptance kills, `telemetry encounter <id> --wcl` |
| `pull-3455-ve.txt/json`, `pull-3455-vd-venom-under-map.txt/json` | the boot 3 kills |
| `vashnik-route-liquid-after-fix.txt` | the leaders' Deadly Venom events after the hold fix |
| `vashnik-route-island-and-infuser-boot2.txt` | va's closed island, vc's Bubbling Magma loop and the route fallback |
| `vashnik-venom-under-map-vd.txt` | vd's damage by target per minute and the venom at z 0 |
| `acceptance.check`, `acceptance-result.txt` | the check and its run on boot 4 |
| `RAW-WINDOWS.md` | the archived raw logs with md5 |
