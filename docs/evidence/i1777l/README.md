# i1777l: chained pulls on Den of Nalorakk Normal against the Mythic+ reference LGJvDXd9Y24gfBR7#4 (item 1777)

Slice i1777l. Before: i1777k's window (bots a9978e750b, `before-ref-i1777k.txt`, read from slice/i1777k; the code between
a9978e750b and the base 16dfc397de is the Nek'zali script, `BotEncounter.cpp` and `BotHazardMgr.*`, no pull or route code).
After wave 1: 6acdd1a4fc (tank walks back to the stop point before the party engages). After wave 2: d35573526d (the
party engages once every chain creature fights it). Staging as i1777k: `docs/evidence/i1748a/dungeon-party.stage
--suffix a` and `--suffix b`, the slice bots.conf (QueueWithoutPlayer 1, DungeonId 3051, PartiesPerDungeon 2, AutoLogin
0/5, SkipFinderItemLevel 1, CombatMetrics 1, SpellHits 1); two parties at once per wave, fresh instances.

## Mechanism

`characters.bot_dungeon_pull_chain` (map, chain, ordinal, spawn): the spawns one pull gathers. When the puller commits
a pack (any picker but `engaged`, not a ranged pull, nobody in combat) holding a spawn of a chain the run has not
gathered, every living spawn of the chain joins the pack (`BotDungeonMgr::ChainBegin`). The tank walks to the nearest
chain creature not fighting the party (auto attack + chase; 10 s per creature, then skipped), the members wait within
6 yd of where the pull opened and open on nothing (`ChainGatherOwnsMovement`, `OpenAllowed`); the gather ends when no
chain creature is left un-engaged, at 45 s, or below 45% tank health (`ChainGatherStep`), and the pack becomes every
creature fighting the party (`ChainEnd`). Rows: `Group.pull.chain` (begin / nothing_to_gather / skip / gathered /
timeout / tank_health / wipe ...).

The compiler (tools/dungeon-guide) has no line for it: `den-of-nalorakk.pull-lines.guide` holds the proposed `pull`
lines; the slice writes the same rows by hand (`sql/updates/characters/master/2026_12_17_01_characters_bot_dungeon_pull_chain.sql`).

## Grouping (reference pull -> chains -> our packs)

`chain_from_packs.py` runs den_ref.py's pairing on i1777k's window and gives each of our packs to the reference pull
holding most of its pairs; `chain_seams.py` splits each pull's spawns at its seams (single link, 40 yd; 60 yd for pull 1
and the Heart of Rage, 90 yd for pull 2). `chain-seams.txt` is the table; a spawn two pulls claim stays in the first.

| reference pull (enemies) | i1777k packs (party a) | chains (spawns, span) |
|---|---|---|
| 1 Spirit of Hunger (25) | 1, 5, 10, 14, 15, 16, 17, 18, 21 | 11 (14, 138 yd), 12 (4, 104 yd) |
| 2 Spirit of Hunger (20) | 8, 12, 13, 19, 26 | 21 (12, 138 yd) |
| 5 Territorial Matriarch (24) | 22, 23, 24, 25 | 51 (21, 83 yd); 52 is one dream pack (inert) |
| 6 Territorial Matriarch (21) | 27-32 | 61 (16, 98 yd), 62 (4, 62 yd) |
| 7 Frigid Mauler (15) | 32-36 | 71 (7, 63 yd), 72 (4, 31 yd) |
| 8 Avatar of Determination (23) | 36-41 | 81 (13, 102 yd) |
| 11 Grizzled Warbringer (32) | 44, 45, 47-50 | 112 (3 packs, 82 yd); 111, 113, 114 single packs |

Survivable: every gather ended with the tank at 99-100% health (largest: chain 51, 21 spawns, 24 creatures fighting);
0 deaths, 0 wipes in 4 runs. No group needed splitting for survival; the seams are for the walk (spans past ~140 yd).

## Results (den_ref.py; `after1-ref.txt`, `after2-ref.txt`)

| | before (i1777k) | after wave 1 | after wave 2 |
|---|---|---|---|
| run time a / b | 1548 / 1520 s | 1412 / 1411 s | 1309 / 1332 s |
| deaths, wipes | 0, 0 | 0, 0 | 0, 0 |
| DPS_ours a / b | 292 / 282 k/s | 294 / 300 k/s | 348 / 350 k/s |
| time ratios in band | 13/14, median 0.95 | 10/14, median 0.93 | 11/14, median 0.85 |
| damage by target in band | 65/72 | 69/72 | 68/72 |
| pairs late past 1.33 | 36/211 (route 22, pack 14) | 45/214 (route 20, pack 25) | 60/222 (route 9, pack 51) |
| replay lowest health first | 28 late | 33 late | 26 late |

Per pull late (wave 2, a / b): pull 1 5/10, pull 2 10/11, pull 5 0/0, pull 6 0/0, pull 7 0/0, pull 8 12/12, pull 11 0/0.

## Why the late count rose

The route lateness is gone (22 -> 9), but the gather is idle time for the damage dealers: the pull's clock starts at the
tank's first hit and nobody else damages until the gather ends. The late pairs sit in the pulls with the longest
gathers (wave 2: chain 21 18-20 s, chain 11 15 s, chain 81 11-12 s; chains 51/61/71 2-8 s have 0 late). Offline check
on `after2-ref.json`: subtracting each pull's gather seconds from its pairs' deaths leaves 23/222 late (from 60). The
higher DPS_ours (area damage on 15-24 creatures) also shortens every scaled allowance (t_scale 0.83-0.88 from ~1.0).
Wave 1's chain 81 ran out its 45 s bound (the tank never reached the stop point 20-25 yd away, all 14 fighting it);
wave 2 has no return walk and no timeout.

Files: `den_ref.py` (from i1777k), `chain_from_packs.py`, `chain_seams.py`, `chain-rows.txt`, `chain-positions.txt`
(world `creature` rows of the chain spawns, slice DB), `chain-seams.txt`, `den-of-nalorakk.pull-lines.guide`,
`after{1,2}-ref.{txt,json}`, `before-ref-i1777k.txt`, `unit-tests.txt`, `RAW-WINDOWS.md`.
