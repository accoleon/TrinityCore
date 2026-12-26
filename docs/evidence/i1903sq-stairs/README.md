# Stairs, causeway and Loa Speaker Nanea at +21 (route `blood`)

14 parties of `blood` (`set.stage`) from the end of Sentinel of Winter to the end of Loa Speaker Nanea, one wave, on commit 9f9b0ca233d.
Compared with the eight keys of `i1903sg-plus21` and 18 logs at +20 and above. Commit a38224a6524 is later than the wave and has not run on a server.

## Result

| | asked | before (7 keys that did not wipe on the causeway) | wave |
|---|---|---|---|
| parties without a death | 13 of 14 | 6 of 7 | 11 of 14 |
| wipes | 0 | 1 | 0 |
| stairs and causeway, both fights, median s | 95 | 140 | 141 |
| Loa Speaker Nanea, median s | 115 | 95 | 112.5 |

The changes did not shorten the stairs and the causeway. The Warbringer reaches the pack 2 to 3 s sooner (median +17.5 s after +20 s) and the pack is
engaged at +6.0 s after +8.5 s, but it then outlives the others by a median of 15 s at about a fifth of its health, and the seconds go there.
The route's own log 26968381 (+24) needs about 119 s for both fights at +21 health, so 95 s is less than that log achieves.

## Loa Speaker Nanea: two groups

Seven fights took 74 to 101 s, seven 124 to 141 s. In every long one the burst windows read `pack few` or `away` with `most` 10 or 11, the causeway
pack, and never opened (`tables/burst-windows.txt`); no member pressed Avatar, Colossus Smash or Shadow Blades after her pull
(`tables/nanea-cooldowns.txt`). In every short one `most` was 1. The count lasts until nothing has fought the party for 6 s. The earlier key
`gad` (131 s) shows the same. a38224a6524 lets a boss at the tank open the window; the expected gain, 40 to 50 s in such a fight, is not measured.

## Deaths

| party | second | member | killer | what stood ready |
|---|---|---|---|---|
| b | 131.6 | Menvarsqb, Arms | Grizzled Warbringer, two melee blows, Primal Echo, spell 1311572; 13 s into the causeway | Die by the Sword on cooldown (used 91 s before); in Battle Stance, Defensive Stance left 8.7 s before; Blessing of Sacrifice withheld, `kept_for_window`, with the forecast below 0 |
| c | 217.8 | Menvarsqc, Arms | Volatile Totem, three strikes a pulse; 25 s into Nanea | Die by the Sword on cooldown (63 s before); Defensive Stance left 2.0 s before; Lay on Hands used 4.5 s before |
| g | 224.5 | Menvarsqg, Arms | Earthquake circle after Volatile Totem; 25 s into Nanea | Die by the Sword on cooldown (75 s before, 37 s left); Defensive Stance not used for 89 s; Lay on Hands used 5.2 s before |

Defensive Stance takes 15 %. By arithmetic on the strikes of `tables/deaths.txt` it would have kept g alive (32,623 missing) and probably b, not c.
So the condition "no death with an own defensive free that would have prevented it" is not met.

## Poison Spear Volley

One member was struck in 14 keys (Elemental, 53 %, lived) against two deaths in the eight keys before. The script gave the bots its own spots in all 108 rows.
Primal Echo: median 25 %, 90th percentile 53 %, as before.

## Not seen in the wave

The straight step off a cut-off navmesh part (`strike_step`) did not occur, and no party wiped, so the rule that corpses wait for a member who still fights
is proven by its unit case only. The totems of Nanea do go with her evade in the core; that part needed no change.

## Files

`tables/` holds the outputs, `readers/` the scripts (`norm.py` first, then the others on its files), `RAW-WINDOWS.md` the archive.
`tables/casts-per-minute.txt` lists every spell of all five members beside log 26968381; spells of ours whose id the log does not hold are given by id.
