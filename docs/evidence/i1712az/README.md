# Item 1712: Bite of Zul'jan (Perfected Guillotine, Venomfang) and Arms Warrior on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712az`, base bots 9d3958ba79. Each wave is three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, three copies: `wave.stage`; `finder 3316`,
`cleared 3470`, `worldstate 31740 5`), auto strategy; the wave's 75 bots were logged out with `park.stage` (one `.bots logout`
each) before the restart, `bots list` then showed only the pool bot Botwarrior.

| wave | build | pulls |
|---|---|---|
| before | 9d3958ba79 (base) | 1 2 3 |
| after | 9be7080e15 | 4 5 6 |

Files: `before-enc*`, `after-enc*` (`telemetry encounter N --ref`, txt and json), `arms-abilities.txt` (`spec_abilities.py`: Arms per
player, k/s, hits/min, per hit, crit %, casts/min), `retail-arms-abilities.txt` (`retail_abilities.py` logic over `wcl-ref events`,
duplicate events dropped), `guillotine-before.txt` / `guillotine-after.txt` (`guillotine.py`, per wearer), `retail-guillotine.txt`
(`retail_guillotine.py` over `wcl-ref events 3421 --ability 1306624,1306604 --kills 5` and `--ability 1306639,1306635`), `fix.check`.

## Per pull

| enc | side | kill s | raid k/s | vs vNkX 3418 | Arms k/s | vs 295.4 | deaths |
|---|---|---|---|---|---|---|---|
| 1 | before | 193.1 | 2839.8 | 0.83 | 202.6 | 0.69 | 0 |
| 2 | before | 190.1 | 2884.4 | 0.84 | 213.6 | 0.72 | 1 |
| 3 | before | 188.9 | 2903.2 | 0.85 | 237.7 | 0.80 | 0 |
| 4 | after | 176.5 | 3107.0 | 0.91 | 306.4 | 1.04 | 0 |
| 5 | after | 172.8 | 3174.0 | 0.93 | 285.9 | 0.97 | 0 |
| 6 | after | 175.8 | 3120.3 | 0.91 | 279.0 | 0.94 | 0 |

Arms median 213.6 -> 285.9 k/s, worst 202.6 -> 279.0.

## Bite of Zul'jan

Items (DB2): Zul'jin's Guillotine Technique 270173 (trinket, ItemEffect 234583 -> 1291728, SpellProcsPerMinute 44: 3.0, haste mod),
Maze-roa, Warlord's Fury 268213 (ItemEffect 232800 -> Venomfang 1291718, SpellProcsPerMinute 117: 5.0, haste mod), Aman'muso
268209. ItemSet 2070 "Bite of Zul'jan" (the three items), ItemSetSpell 7655: 1291726 at 2 pieces, "Perfect your Guillotine
technique to ricochet to a second nearby enemy, dealing $s2% (100) of its damage and applying Venomfang to both targets".
Perfected Guillotine 1306624 is the same spell as Guillotine 1306604 with EffectChainTargets 2. Wearers in the stage: Lougaem
(Arms), Rasarr (Retribution) and Liagletox (Unholy) wear the trinket and Maze-roa (set active), Brardul (Retribution) the trinket
only. The proc rate was not the defect: retail is 4.5-5.3 procs/min (10.1 hits/min for 2 targets a proc); ours was 2.5-7.8 procs/min.

Causes: `spell_item_zuljins_guillotine_technique` always cast 1306604 (no set bonus); Maze-roa's 1291718 has two dummy effects and
no script, so Venomfang 1306635 was never applied (0 Venomfang damage before).

| per wearer | retail hits/min, k/s, per hit | before | after (enc 4 / 5 / 6) |
|---|---|---|---|
| Arms Perfected Guillotine | 9.0, 14.3, 95.6k | Guillotine 5.3 / 5.0 / 3.2, 6.4-9.4 k/s | 9.2 / 7.6 / 5.5, 17.7 / 13.3 / 7.4 k/s, 82-115k |
| Retribution (set) | 10.1, 18.7, 110.8k | Guillotine 2.8 / 6.0 / 4.1 | 14.3 / 11.1 / 8.2, 25.4 / 19.1 / 15.9 k/s |
| Unholy | 10.1, 17.2, 102.2k | Guillotine 7.8 / 5.7 / 7.0 | 17.0 / 20.1 / 19.1, 33.0 / 36.4 / 32.5 k/s (high, below) |
| Retribution, trinket only (Guillotine 1306604) | 4.9, 10.4, 128.8k | 4.3 / 2.5 / 5.7 | 4.4 / 4.9 / 5.8 (unchanged) |
| Venomfang ticks (Arms / Ret / Unholy) | 63.7 / 62.2 / 65.2 per min, 2.0-2.8 k/s | 0 | 47-70 / 50-59 / 88-94 per min, 1.4-4.1 k/s |
| Venomfang Burst | 30.7 / 38.2 / 34.8 per min, 1.9-2.3 k/s | 0 | 15-22 / 23-33 / 46-65 per min, 0.9-4.0 k/s |

Open: Unholy procs about 9.5 Perfected Guillotines a minute (before: 5.7-7.8 Guillotines) against retail's 5.2; the trinket's
SpellProcsPerMinuteMod is a haste mod with Param 4, which `CalcPPMHasteMod` reads as `ModHasteRegen`, a field the melee haste
aura handlers also scale (`AuraEffect::HandleModMeleeHaste`). Not measured.

## Arms (retail Warrior-Arms#7, 295.4 k/s; hero tree Slayer)

| ability | retail k/s, hits/min, per hit | before | after | cause / fix |
|---|---|---|---|---|
| Deep Wounds 262115 | 20.4, 106.0, 11.5k | 4.4, 53.7, 4.9k | 10.4, 95.3, 6.6k | Mortal Wounds 1261062 ("Mortal Strike and Slam critical strikes inflict Deep Wounds") had no script (dummy effect): only Execute (1261060) applied it. Fix `spell_warr_mortal_wounds` (Mortal Strike, Slam, Heroic Strike crits). Retail refreshes each twin about 20 times a minute (`wcl-ref events --ability 262115`); per tick still 0.57 of retail |
| Execute 260798 | 39.8, 20.6, 116.0k | 24.8, 12.7, 117.1k | 41.8, 19.3, 129.8k | Tactical Edge 1261051 ("Colossus Smash immediately grants 1 use of Sudden Death") not implemented; Sudden Death 52437 4.2-4.5/min -> 7.8-8.3/min (retail 7.5) |
| Dreadnaught 315961 | 11.3 (7.1 hits/min, 95k) | 0 | 1.0, 1.6, 39.3k | Dreadnaught 262150 not implemented; now each Overpower target hit sends the wave (TARGET_UNIT_RECT_CASTER_TO_DEST_ENEMY, 10 yd) at the other enemies in its line (SimulationCraft 12.1 `secondary_targets_only`). Hits only when the other twin is in the line: 1.6 hits/min against 7.1 |
| Mortal Strike 12294 | 46.1, 24.0, 115.3k | 54.0, 32.2, 100.6k | 71.2, 40.3, 105.9k | more Executioner's Precision from the extra Executes |
| Bladestorm 50622 | 21.5, 30.0, 43.0k | 18.6, 30.5, 36.6k | 28.8, 42.1, 41.1k | Unrelenting Onslaught's cut per Sudden Death |
| Reap the Storm 446005 | 19.7, 14.2, 83.0k | 10.8, 7.9, 82.1k | 20.1, 13.1, 91.7k | Imminent Demise per Sudden Death |
| Slayer's Strike 445579 | 19.5, 12.0, 97.7k | 11.7, 7.6, 92.6k | 16.1, 9.6, 100.6k | |
| Perfected Guillotine 1306624 | 14.3, 9.0, 95.6k | Guillotine 8.3, 4.5, 110.8k | 12.8, 7.4, 103.2k | above |
| Venomfang + Burst | 2.1 + 1.9 | 0 | 1.7 + 1.2 | above |
| Overpower 7384 | 31.0, 16.1, 115.3k | 26.4, 14.4, 110.2k | 27.9, 16.2, 103.3k | |
| Heroic Strike 1269383 | 33.5, 14.6, 137.5k | 25.9, 12.0, 130.1k | 25.1, 12.6, 120.0k | |
| Melee | 13.3, 30.7, 25.9k | 13.1, 29.7, 26.5k | 14.5, 30.6, 28.5k | |
| Cleave 845 | 6.5, 6.7, 57.6k | 4.2, 6.1, 41.3k | 3.6, 5.5, 39.9k | Collateral Damage 334779 not implemented |
| Rend 388539 | 4.7, 50.9, 5.5k | 3.6, 41.8, 5.2k | 3.5, 39.0, 5.4k | |

Sweeping Strikes 260708 uptime 93 % (retail 90.5 %), so Broad Strokes 1261049 (Colossus Smash grants 6 stacks) was left alone.
Casts per minute after: Execute 11.3-12.3 (retail 12.4), Colossus Smash 2.7 (2.2), Overpower 8.5 (8.6).
