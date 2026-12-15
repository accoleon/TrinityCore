# Item 1712 slice i1712ak: Frost Mage damage on The Twin Fangs (3421, raid finder)

Rosters: vNkXcCVTYx2p8BZD#1 (Kiazotho, Frostfire, Flash Freeze) and YrXcwT3CxzbGtPQg#6 (Kroudorkrei Frostfire,
Disorthort Spellslinger with Flash Freeze); per wave 2 vNkX + 2 YrXc raids at once (`mkwave.py`), each wave logged out
(`*-park.stage`) before the next restart. Base bots 5f77ae8f34.

Waves: before = 5f77ae8f34 (pulls 1-4); after1 = d9b9c34548 (pulls 5-8); after2 = b8ff9b3d38 (pulls 9-12, Nek'zali 13-14).
Per bot per ability: `before-frost.txt`, `after1-frost.txt`, `after2-frost.txt` (`frost_bots.py`); retail per ability:
`wcl-frost.txt` (`wcl_frost.py` over `wcl-ref events --json`); pulls: `enc<N>.txt/.json` (`telemetry encounter N --ref`).
SimulationCraft list: `simc-midnight-mage_frost.simc`.

## Frost k/s per bot (pull duration)

| bot | retail | before | after1 | after2 |
|---|---|---|---|---|
| Kiazotho (vNkX) | 149.1 | 113.5, 100.6 | 91.1, 104.4 | 109.8, 107.8 |
| Kroudorkrei (YrXc, Frostfire) | 83.3 | 52.5, 54.1 | 62.5, 64.2 | 53.2, 58.8 |
| Disorthort (YrXc, Spellslinger) | 102.9 | 51.9, 51.9 | 57.8, 56.6 | 61.0, 57.2 |
| pooled mean of 6 | | 70.8 | 72.8 | 74.6 |
| Sithelrir (Nek'zali) | 48.8 | - | - | 42.2, 46.8 |

## Pulls

| pull | wave | roster | kill s | deaths | raid k/s | ratio vs vNkX 3418 |
|---|---|---|---|---|---|---|
| 1 | before | vNkX | 207.8 | 0 | 2640.2 | 0.77 |
| 4 | before | vNkX | 195.5 | 0 | 2806.4 | 0.82 |
| 2 | before | YrXc | 210.3 | 0 | 2608.9 | 0.76 |
| 3 | before | YrXc | 209.8 | 0 | 2615.4 | 0.77 |
| 5 | after1 | vNkX | 196.5 | 0 | 2792.1 | 0.82 |
| 6 | after1 | vNkX | 199.6 | 0 | 2748.1 | 0.80 |
| 7 | after1 | YrXc | 214.8 | 0 | 2553.9 | 0.75 |
| 8 | after1 | YrXc | 219.5 | 0 | 2499.8 | 0.73 |
| 9 | after2 | vNkX | 199.6 | 0 | 2748.6 | 0.80 |
| 10 | after2 | vNkX | 203.0 | 0 | 2702.0 | 0.79 |
| 11 | after2 | YrXc | 203.8 | 0 | 2691.5 | 0.79 |
| 12 | after2 | YrXc | 215.4 | 0 | 2546.5 | 0.75 |
| 13 | after2 | Nek'zali | 136.4 | 0 | 2265.2 | 1.11 (vs 2042.5) |
| 14 | after2 | Nek'zali | 140.0 | 0 | 2206.6 | 1.08 (vs 2042.5) |

## Per ability, Kiazotho (k/s): retail vNkX / before (pull 1) / after2 (pull 9)

Shatter 1246949 42.4 / 57.5 / 34.0; Glacial Spike 228600 25.6 / 34.3 / 25.6; Flurry 228354 21.2 / 0 / 15.3;
Ignite 1262887 11.2 / 0 / 0; Frostfire Bolt 468655 7.8 / 0 / 11.6; Frozen Orb 84721 6.3 / 0 / 5.1; Comet Storm 153596
4.5 / 4.2 / 5.0; Ray of Frost 205021 4.2 / 4.4 / 5.4; Ice Lance 228598 3.1 / 11.6 / 6.2.
Casts/min retail / before / after2: Ice Lance 8.2 / 45.3 / 26.5; Flurry 7.9 / 0 / 6.0; Frostfire Bolt 6.0 / 0 / 12.3;
Glacial Spike 3.75 / 4.6 / 3.9. Fingers of Frost 44544: retail 9 applications per kill; before 1 application and 1514
refreshes (sources proc:379993/<every harmful spell>), after2 26 applications (spell:199786 13, Fingers of Frost 112965).

## Causes and fixes

| defect | read | fix |
|---|---|---|
| Flash Freeze 379993 granted Fingers of Frost on every harmful spell (Shatter hits, Ice Lance, Comet Storm): Ice Lance every global cooldown, no Flurry or Frostfire Bolt | encounter_aura sources `proc:379993/1246949=1140`; DB2 379993 effect 1 dummy with trigger 44544 and no class mask, ProcTypeMask 0x10000 | spell_proc row with no proc flags; spell_mage_glacial_spike grants 44544 at effect 0's chance on the cast |
| Frozen Orb 84721 dealt no damage (retail 2.7-10.3 k/s) | no 84721 row in any pull; areatrigger 8661 had no script | at_mage_frozen_orb: flies forward, pursues the target, 84721 every 500 ms (retail ticks every 0.5 s, about 30 per target) |
| Flurry fired 6 missiles per target (retail 4: Kiazotho 4 on Vexhul at 41.69-42.91 s) | 44614 effects 1-4 trigger 228596; the script's effect-0 event fired 2 more | the event is removed |
| Ice Lance and Glacial Spike Freezing counts fixed at 4 and 3 | Heart of Ice 1247799 / Polished Focus 1261082 (PointsIndex3 +1) and Glacial Chill 1280779 (PointsIndex2 +2) modify 1246769's effects | read from the Shatter passive's effect amounts |
| Brain Freeze 190447 never procs (retail 5-14 per kill) | no 190446 application in any pull, before or after | NOT FIXED: the talent's proc data is empty; spell_mage_brain_freeze on 116/431044 AfterCast is bound and loaded, still no 190446 (open) |
| Rotation | SimulationCraft frostfire list | Glacial Spike > Flurry on Brain Freeze > Ice Lance at 2 Fingers > Ray of Frost > Frozen Orb > Blizzard > Ice Lance on Fingers or 4 Freezing > Flurry > Frostbolt |

Open (ordered by retail damage not dealt): Ignite 1262887 absent on both Frostfire bots (11.2 and 5.5 k/s retail);
Frost Splinter 443722 absent on the Spellslinger bot (7.6-11.4 k/s retail); Brain Freeze; Shatter per Ice Lance.
