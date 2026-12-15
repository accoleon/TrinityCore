# Item 1712: Arms and Retribution per-hit and cadence on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712m`, base bots 37357da7f2. Three concurrent raids per wave (`before-wave.stage`: vNkX twice + YrXcwT3CxzbGtPQg#6,
`finder 3316` + `cleared 3470`; `after-wave.stage`, `final-wave.stage` are the same bots with other two-letter suffixes, composed
by `mkwave.py`/renaming because `--suffix` cuts names). `final-wave.stage` also holds two Nek'zali raids (i1712k's
`nekzali-wave.stage`, renamed). Each wave's bots were logged out (`park-*.stage`) before the next restart.
`Bot.Debug.SpellHits = 1` and `Logger.spells.warrior=2,Server` in the slice configs only (per-hit modifier lists, debug lines).

| wave | build | pulls |
|---|---|---|
| before | 37357da7f2 | 1 2 3 |
| after | b205b9f4a3 (all fixes but the Bladestorm cut) | 4 5 6 |
| final | 187d1cd4a7 (branch source) | 7 8 9; Nek'zali 10 11 |

`pulls.txt` (`pulls.py`), `arms-abilities.txt`, `ret-abilities.txt` (`spec_abilities.py`: per player k/s, hits/min, per hit,
crit %, casts/min), `retail-per-ability.txt` (from `retail-*-events.json`, `wcl-ref events`), telemetry per pull
`before-enc*`, `after-enc*`, `final-enc*`, `nekzali-enc*` (`telemetry encounter N --ref`), `final-wave-counts.txt` (debug
line counts in the archived final-wave log), `final.check`.

## Arms (retail Warrior-Arms#7, 295 k/s)

| ability | retail /min, per hit | before | final | cause / fix |
|---|---|---|---|---|
| Bladestorm 446035 casts | 4 per 160 s (1.5/min) | 3 per pull (0.75/min) | 5-6 per pull (1.3-1.65/min) | Unrelenting Onslaught's cut went to the charge only (`ModifyChargeRecoveryTime`); 446035 also has RecoveryTime 90000, which the cast starts. Debug read: `cuts 446035 by 20000 ms: 74107 -> 74107 ms`; after `ModifyCooldown`: `19722 -> 0 ms` |
| Bladestorm strike 50622 | 30.0/min, 43.0k | 11.6/min, 34.7k | 29.0/min, 37.1k | same |
| Mortal Strike 12294 | 24.0/min, 115.3k | 21.6/min, 81.2k | 30.3/min, 103.2k | Executioner's Precision 386633 (+35 % per stack) never applied for Execute 163201: the spell_proc row's class mask held only Massacre's Execute 281000; now both |
| Overpower 7384 | 16.1/min, 115.3k | 17.5/min, 83.1k | 16.0/min, 101.5k | Overwhelmed 445836 (Overwhelming Blades, Unrelenting Onslaught) and Heroic Might 1292058 were not implemented |
| Heroic Strike 1269383 | 14.6/min, 137.5k | 12.1/min, 106.0k | 13.4/min, 122.2k | Heroic Might: Heroic Strike stacks, Colossus Smash adds 3 % per stack to its debuff |
| Execute 260798 | 20.6/min, 116.0k | 14.5/min, 90.7k | 12.4/min, 123.3k | Overwhelmed, Heroic Might |
| Slayer's Strike 445579 | 12.0/min, 97.7k | 8.9/min, 77.4k | 8.7/min, 93.0k | same |
| Reap the Storm 446005 | 14.2/min, 83.0k | 9.3/min, 65.3k | 9.7/min, 89.9k | same |
| Deep Wounds 262115 | 106/min, 11.5k | 53.3/min, 4.1k | 52.7/min, 4.8k | not fixed |

Arms per player: before 159.2 k/s, after 176.7, final 215.6 (pulls 209 / 233 / 202).

## Retribution (retail #5 / #6, 277 / 218 k/s)

| ability | retail /min, per hit | before | final | cause / fix |
|---|---|---|---|---|
| Blade of Justice 184575 | 14.6 hits/min for 9.4 casts | 11.3 hits for 11.3 casts | 13.7 hits for 11.4 casts | Walk Into Light 1263782 not implemented: during the wings Hammer of Wrath casts Blade of Justice (1 s recovery, no charge); Avenging Wrath grants 2 Holy Power and Blessing of An'she |
| Blessing of An'she 445206 | applied every 15-20 s | never | 122 procs + 53 Walk Into Light grants in the final wave | 445200 has no proc-capable effect: spell_proc row (its client 2 procs per minute) + script |
| Final Verdict 383328 | 8.6 / 9.4 casts, 91 / 101k | 5.5/min, 67.1k | 8.0/min, 66.0k | more Holy Power; non-crit per hit is 0.85-0.93 of retail, crit rate 39 vs 48-56 %, and 70 % of retail's hits carry the Judgment debuff (1.26-1.3 amount/unmitigated) |
| Divine Storm 53385 | 52.4 / 32.2 hits, 45 / 44k | 33.4/min, 33.5k | 34.3/min, 35.1k | same |
| Divine Arbiter 1306923 | 10.9 / 12.4/min, 139k | 5.5/min, 99.0k | 6.7/min, 101.4k | Divine Purpose rolls at 20 % (10 + 2pc) and procs at 17.9 % (202 of 1130 rolls): the gap is the spender count (ours 22/min, retail 28-31) |
| Dawnlight 431380 | 52.8 / 47.2/min, 30-32k | 22.4/min, 22.7k | 22.9/min, 22.6k | Endless Gleam 1263787 implemented (957 extensions in the final wave) but ticks did not rise: every Wake of Ashes puts all its Dawnlights on the same boss (Rasarrca: Vexhul x3), each refreshing the last; retail puts them on both bosses (Ithraz 17.8 s, Vexhul 20.5 s) |

Retribution per player: before 130.3 k/s, after 140.1, final 141.7.

## Pulls

| enc | wave | kill s | raid k/s | vs vNkX 3418 | Arms | Ret mean | deaths |
|---|---|---|---|---|---|---|---|
| 1 | before | 242.5 | 2263.8 | 0.66 | 175 | 121.0 | 2 |
| 2 | before | 243.3 | 2267.6 | 0.66 | 175 | 127.6 | 1 |
| 3 | before | 228.1 | 2404.9 | 0.70 | 126 | 143.1 | 1 |
| 4 | after | 245.4 | 2235.5 | 0.65 | 94 (2 deaths) | 134.9 | 3 |
| 5 | after | 228.8 | 2397.9 | 0.70 | 268 | 135.0 | 1 |
| 6 | after | 225.5 | 2433.0 | 0.71 | 174 | 150.9 | 1 |
| 7 | final | 233.4 | 2350.6 | 0.69 | 209 | 132.4 | 3 |
| 8 | final | 247.7 | 2238.8 | 0.65 | 233 | 130.1 | 0 |
| 9 | final | 218.5 | 2511.1 | 0.73 | 202 | 164.8 | 2 |

Nek'zali (YrXcwT3CxzbGtPQg#1, 2042.5 k/s): enc 10 152.7 s, 2121.1 k/s, 1.04, 0 deaths; enc 11 139.1 s, 2220.6 k/s, 1.09, 0
deaths (i1712k: 1.08 / 1.08).

## Withdrawn

Dawnlight on Divine Storm sent to an enemy without the paladin's Dawnlight (SimulationCraft `holy_power_consumer_t::impact`):
measured in a fourth wave on 3b60d87464; a kept charge was spent on a Divine Storm proc event whose action target is the paladin
(`-> 431381 on Rasarrea`). Not on the branch.
