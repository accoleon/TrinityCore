# Item 1712 slice i1712am: Frost Mage procs and hero-talent damage on The Twin Fangs (3421, raid finder)

Rosters: vNkXcCVTYx2p8BZD#1 (Kiazotho, Frostfire) and YrXcwT3CxzbGtPQg#6 (Kroudorkrei Frostfire, Disorthort
Spellslinger); per wave 2 vNkX + 2 YrXc raids at once (`mkwave.py`), Nek'zali from `3470-raid-finder-nekzali.stage`.
Each wave logged out (`*-park.stage`) before the next restart. Base: bots 7f2659927a.

Waves: before = base + Brain Freeze debug lines (pulls 1-4); after1 = b71b2bd214 (Molten Chill, Frost Splinters, Brain
Freeze positive; pulls 5-8, Nek'zali 9-10); after2 = 59a7667d77 (+ Ice Lance cleave shatters, rotation Freezing gates;
pulls 11-14, Nek'zali 15-16); after3 = 5b72e163db (+ Fractured Frost; pulls 17-20, Nek'zali 21-22).
Per bot per ability: `before-frost.txt`, `after-frost.txt` (after1), `after2-frost.txt`, `after3-frost.txt`,
`nekzali*-frost.txt` (`frost_bots.py`); retail: `wcl-frost.txt`; pulls: `enc<N>.txt/.json` (`telemetry encounter N
--ref`). Retail Ignite triggers: `ign.py`; retail Shatter per Ice Lance: `shat.py`. Acceptance: `setup.check`.

## Frost k/s per bot

| bot | retail | before | after1 | after2 | after3 |
|---|---|---|---|---|---|
| Kiazotho (vNkX, Frostfire) | 149.1 | 90.9, 98.4 | 116.0, 110.6 | 99.8, 123.5 | 161.1, 150.9 |
| Kroudorkrei (YrXc, Frostfire) | 83.3 | 65.7, 64.8 | 64.9, 73.0 | 70.8, 69.7 | 83.3, 85.9 |
| Disorthort (YrXc, Spellslinger) | 102.9 | 61.3, 66.5 | 68.7, 71.1 | 71.5, 72.2 | 84.9, 82.0 |
| Sithelrir (Nek'zali, Frostfire) | 48.8 | - | 44.5, 46.7 | 50.1, 45.5 | 50.3, 46.3 |

## Pulls (raid k/s ratio against vNkX 3418; Nek'zali against 2042.5)

| pull | wave | roster | kill s | deaths | raid k/s | ratio |
|---|---|---|---|---|---|---|
| 1 | before | vNkX | 202.0 | 0 | 2716.1 | 0.79 |
| 4 | before | vNkX | 195.1 | 0 | 2812.0 | 0.82 |
| 2 | before | YrXc | 203.7 | 0 | 2692.6 | 0.79 |
| 3 | before | YrXc | 211.5 | 0 | 2593.3 | 0.76 |
| 5 | after1 | vNkX | 198.8 | 0 | 2759.2 | 0.81 |
| 6 | after1 | vNkX | 196.1 | 0 | 2796.9 | 0.82 |
| 7 | after1 | YrXc | 209.0 | 0 | 2624.4 | 0.77 |
| 8 | after1 | YrXc | 198.1 | 0 | 2770.0 | 0.81 |
| 9 | after1 | Nek'zali | 137.3 | 0 | 2249.3 | 1.10 |
| 10 | after1 | Nek'zali | 139.7 | 0 | 2211.1 | 1.08 |
| 11 | after2 | vNkX | 197.1 | 0 | 2782.9 | 0.81 |
| 12 | after2 | vNkX | 197.1 | 0 | 2783.0 | 0.81 |
| 13 | after2 | YrXc | 207.2 | 0 | 2647.6 | 0.77 |
| 14 | after2 | YrXc | 197.6 | 0 | 2776.8 | 0.81 |
| 15 | after2 | Nek'zali | 149.8 | 0 | 2223.0 | 1.09 |
| 16 | after2 | Nek'zali | 142.0 | 0 | 2175.4 | 1.07 |
| 17 | after3 | vNkX | 185.8 | 0 | 2951.9 | 0.86 |
| 20 | after3 | vNkX | 192.8 | 0 | 2845.0 | 0.83 |
| 18 | after3 | YrXc | 199.6 | 0 | 2749.2 | 0.80 |
| 19 | after3 | YrXc | 198.0 | 0 | 2771.3 | 0.81 |
| 21 | after3 | Nek'zali | 134.7 | 0 | 2292.9 | 1.12 |
| 22 | after3 | Nek'zali | 135.8 | 0 | 2274.0 | 1.11 |

## Per ability, retail / before / after3 (k/s)

Kiazotho: Shatter 1246949 42.4 / 24.3 / 51.1; Glacial Spike 228600 25.6 / 17.7 / 36.3; Flurry 228354 21.2 / 18.8 / 25.5;
Ignite 1262887 11.2 / 0 / 11.5; Frostfire Bolt 468655 7.8 / 10.7 / 13.6; Frozen Orb 84721 6.3 / 4.8 / 4.3; Ice Lance
228598 3.1 / 6.1 / 8.4. Ice Lance hits per cast: retail 38/22, after3 133/68.
Kroudorkrei: Ignite 5.5 / 0 / 7.5-7.7; Shatter 19.8 / 19.2-20.0 / 25.8-27.2.
Disorthort: Frost Splinter 443722 7.6 (577 hits) / 0 / 6.4 (530), 5.2 (422); Shatter 32.4 / 19.3-19.8 / 29.3-29.8; Frozen
Orb 10.3 / 5.9-6.5 / 9.2-9.6; Ray of Frost 9.1 / 6.1-7.4 / 5.2-7.6; Glacial Spike 14.7 / 9.4-13.8 / 12.0-12.1.
Brain Freeze 190446 applications per kill (encounter_aura, after the positivity fix): 10-18 (retail 14, 10, 5).

## Causes and fixes

| defect | read | fix |
|---|---|---|
| Brain Freeze 190446 "never applied" | `brain-freeze-before.txt`: every Frostbolt/Frostfire Bolt rolls the talent (31.5-36 %), 10-17 casts of 190446 per bot per kill return SPELL_CAST_OK with the aura up, each spent by a Flurry. The encounter report skips non-positive auras (`AuraRowOf`, `IsPositive`); 190446 effect 0 is ADD_PCT_MODIFIER ChangeCastTime +1, which `_isPositiveEffectImpl` makes negative | SpellInfo.cpp: 190446 is positive (a self buff on retail); the aura rows now show 10-18 per kill |
| Ignite 1262887 absent | Molten Chill 1262844 (Frost: Frostfire spells apply Ignite, effect 0 = 30 % over 9 s) has SPELL_ATTR3_CAN_PROC_FROM_PROCS and no class mask, so no proc data is generated; Heat Sink 1248002 makes Flurry Frostfire through SPELL_AURA_MOD_ABILITY_SCHOOL_MASK (not implemented). Retail: every Flurry hit (164/164) and every direct Frostfire Bolt hit (31/31) refreshes Ignite (`ign.py`) | spell_proc row + spell_mage_molten_chill: on a direct hit whose school after the mage's school-mask auras holds Fire and Frost, cast 1262887 with 30 % / 9 per tick (rolling periodic) |
| Frost Splinter 443722 absent | no script for any Spellslinger talent | Splintering Sorcery (Frostbolt, Flurry, Glacial Spike + Signature Spell 2), Force of Will (Ice Lance: 1 per 2 Freezing shattered from the primary), Splinterstorm (Ray of Frost ticks; 1247908 for 10 s doubles), Augury Abounds (10 % for 8), Spellfrost Teachings (-300 ms Frozen Orb), Infused Splinters (15 % Freezing) |
| Ice Lance second target | Fractured Frost 378448 (Ice Lance strikes 1 more target at 50 %, more Freezing first) had no script; retail 38 Ice Lance hits for 22 casts, each with its own Shatter | spell_mage_ice_lance strikes the extra target; spell_mage_ice_lance_damage takes effect 1 percent for it and shatters its Freezing |
| Shatter model | retail one Shatter event per Ice Lance hit on its target (Kiazotho mean 97.6 k) plus one splash (30.7 k); splash/primary 0.31 = effect 1 / effect 0 coefficient (0.273 / 0.915), so both are scaled by the stacks: the same damage as one 1246949 per stack | event granularity kept |
| Rotation | SimulationCraft: Frostfire Ice Lance at 12 Freezing, Spellslinger at 6 or Fingers of Frost | 64_frost.dsl rows; Ice Lance stays at 16-26/min because the bots cast it while moving (`event` rows `moving_cast`, rule line 137: 41 of Kiazothoqa's Ice Lances) |

Ward of the Uncoiled 1305773 on a Vile Alchemist's Band 268249 wearer (`.bots knows Shasuhiathpa 1305773`):
`aura 1305773 effect 0: aura type 507, misc 6888, amount -7`.
