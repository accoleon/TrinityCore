# Item 1712: Demonology Warlock and Feral Druid on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712n`, base bots 82c5de2825 (holds i1712m). Each wave is three raids fighting at once (vNkX twice + YrXcwT3CxzbGtPQg#6,
`finder 3316` + `cleared 3470` + `worldstate 31740 5`), composed by `mkwave.py` with two-letter suffixes because `--suffix`
cuts names (a suffix that makes three equal letters in a row, `Kicharr` + `rc`, is refused: use another letter). Each wave's
bots were logged out (`park-*.stage`) before the next restart. `Logger.spells.dmgcalc` (own `DmgCalc.log` appender) and
`Logger.spells.warlock=2` in the slice config only. The Feral is only in the vNkX roster (two Ferals per wave); the
Demonology Warlock is in all three.

| wave | build | pulls |
|---|---|---|
| before | 82c5de2825 | 1 2 3 |
| after | 91d953ab07 (Feral Frenzy bound to the wrong aura type, Burning Cleave from spell power only, Ravage) | 4 5 6 |
| final | 0f2948aee3 (+ Feral Frenzy, Burning Cleave weapon + spell power, Felguard coefficients, Implosion line of sight) | 7 8 9; Nek'zali 10 11 |
| omen | f44ed109c4 (+ Omen of Clarity procs per minute) | 12 13 14 |

Files: `pulls.txt` (`pulls.py`: kill time, raid k/s, ratio to vNkX 3418.1 k/s, Demonology and Feral k/s per pull),
`demonology-abilities.txt`, `feral-abilities.txt` (`spec_abilities.py`: per player k/s, hits/min, per hit, crit %, casts/min,
rows above 0.5 k/s), `retail-demonology.txt` (`retail_abilities.py` over `retail-events-*.json`, `wcl-ref events 3421
--type damage --limit 0 --json`), telemetry per pull `before-enc*`, `after-enc*`, `final-enc*`, `nekzali-enc*`, `omen-enc*`
(`telemetry encounter N --ref`, text and JSON), `final.check`.

## Demonology (retail Warlock-Demonology 1, 248 k/s)

| ability | retail k/s, hits/min, mean (median) | before | final | cause | fix |
|---|---|---|---|---|---|
| Implosion 196278 | 5.2, 30.0, 10.3 k (9.5) | 0 (37 Implosion casts, no explosion) | 5.6, 38.6, 8.7 k | `CastSpell(target->GetPosition(), 196278)` failed CheckCast with SPELL_FAILED_LINE_OF_SIGHT (71) on every explosion: the destination is the boss's feet below the ledge; the bosses' unit line of sight passes, a destination's does not | `disables` row 196278 flag 64 (ignore line of sight) |
| Burning Cleave 1264093 (Demonic Tyrant 250289) | 31.3, 34.5, 54.5 k (41.8) | 4.7, 12.4, 22.7 k | 6.6, 12.8, 31.0 k | the Tyrant had no spell power: the spell's 0.96 coefficient added nothing; spell power alone (after wave) gave 8.4 k per hit | the Tyrant carries its owner's spell power (SimulationCraft sp_from_sp 1.0) on top of the weapon damage the script already set |
| Legion Strike 30213 (Felguard 17252) | 2.1, 9.7, 12.8 k | 3.3 k per hit | 10.2 k before crit (DmgCalc) | the Felguard took 0.57 x the warlock's spell power as attack power and 0.15 x as spell power | 1.82412 x and 1.74228 x (SimulationCraft's validated Felguard coefficients) |
| Fel Firebolt 104318 | 63.1 (To Hell and Back imps 44.5 at 10.0 k, Hand of Gul'dan imps 18.6 at 4.1 k) | 34.8, 513, 4.1 k | 34.9, 529, 4.0 k | open: hits/min match retail; per hit is 0.6 of retail's mix. Guardians have no spell modifier owner (`WorldObject::GetSpellModOwner` returns the owner only for pets and totems), so DmgCalc does not log them | - |
| Diabolist (Wicked Cleave 432120, Ruination 434636, Infernal Bolt 434506, Chaos Salvo 432596, Abyssal Dominion 456323) | 23.3 k/s together | absent | absent | the hero tree has no script or rotation line (no reference in `spell_warlock.cpp`) | not done |
| Isolated Implosion 1306077 | 13.2, 16.9, 47.0 k | 3.8, 5.7, 39.9 k | 3.5, 5.4, 38.6 k | open: the procs (an imp out of energy) run at a third of retail | - |
| Hand of Gul'dan 86040 | 9.8, 33.0, 17.9 k | 3.0, 20.9, 8.7 k | 3.0, 21.2, 8.6 k | open | - |

## Feral (retail Druid-Feral 1, 205 k/s)

| ability | retail k/s, hits/min, mean (median) | before | final | cause | fix |
|---|---|---|---|---|---|
| Feral Frenzy 274838 | 17.2, 27.3, 37.7 k | 0 (cast 6 times per pull) | 4.8, 13.5, 21.4 k | 274837's effect 1 is a periodic dummy aura every 200 ms with no trigger spell: nothing struck | spell/aura script pair: each tick casts 274838 at the cast's target |
| Ravage 441591 | 19.8, 9.7, 121.9 k (110.1); 7.5 Ravage buffs a minute | 0 | 4.2, 2.7, 94.1 k; 2.2 buffs a minute | Ravage 441583 (dummy, auto attack proc) had no script, so no Ravage 441585 | 5 % per auto attack (Limb from Limb 1271540 raises it, SimulationCraft), Ravage consumes 441585 and shares the Ferocious Bite energy script. Killing Strikes 441824 (Tiger's Fury) and Claw Rampage 441835 (Berserk) sources not done |
| Clearcasting 135700 | 13.5 applications/min, 57.8 % uptime | 3.1/min, 1.9 % | omen wave 10.2/min, 8.4 % | Omen of Clarity 16864's spell_proc row rolled a flat 6 % per swing | 7 procs per minute of weapon speed, Moment of Clarity 236068 +30 % (SimulationCraft) |
| Rip 1079 | 43.3, 97.0, 26.8 k | 11.0, 35.8, 18.5 k | 12.0, 38.3, 18.8 k | open: Primal Wrath 285381 is the Rip spreader; it hits 2.0 targets a cast in both (retail 13.9 hits for 7.1 casts a minute, ours 7.7 for 3.8): ours casts it half as often for want of combo points | - |
| Swipe 106785 | 12.4, 32.2, 23.0 k | 2.0, 3.4 | 1.4, 2.3 | open: retail builds with Swipe (17 casts/min, Shred 1.5); ours with Rake (12-15/min) and Swipe 1.2/min: energy-starved | - |

Per player k/s (`*-abilities.txt` totals): Demonology 63.2 before, 58.0 after, 71.0 final, 70.0 omen (retail 248);
Feral 77.7 before, 76.4 after, 86.3 final, 90.7 omen (retail 205). Feral active % (telemetry): 62 / 72 before, 66 / 69 final,
78 / 69 omen (retail 97.6 %).

## Pulls (`pulls.txt`; vNkX 160.2 s, 3418.1 k/s)

| enc | wave | kill s | raid k/s | vs vNkX | Demonology k/s | Feral k/s | deaths |
|---|---|---|---|---|---|---|---|
| 1 | before | 242.9 | 2258.9 | 0.66 | 73 | 70 | 1 |
| 2 | before | 213.9 | 2564.4 | 0.75 | 41 (YrXc) | - | 1 |
| 3 | before | 222.7 | 2463.1 | 0.72 | 74 | 86 | 0 |
| 4 | after | 228.4 | 2402.4 | 0.70 | 67 | 79 | 0 |
| 5 | after | 229.3 | 2394.2 | 0.70 | 42 (YrXc) | - | 0 |
| 6 | after | 245.8 | 2244.5 | 0.66 | 64 | 74 | 0 |
| 7 | final | 237.4 | 2311.0 | 0.68 | 74 | 83 | 0 |
| 8 | final | 224.1 | 2447.8 | 0.72 | 56 (YrXc) | - | 0 |
| 9 | final | 232.2 | 2363.0 | 0.69 | 83 | 90 | 0 |
| 12 | omen | 223.0 | 2460.6 | 0.72 | 73 | 98 | 0 |
| 13 | omen | 218.0 | 2517.1 | 0.74 | 62 (YrXc) | - | 0 |
| 14 | omen | 237.1 | 2317.5 | 0.68 | 75 | 84 | 1 |

Nek'zali (YrXcwT3CxzbGtPQg#1, 2042.5 k/s) on the final build: enc 10 143.6 s, 2270.6 k/s (1.11), 0 deaths; enc 11 144.0 s,
2145.0 k/s (1.05), 0 deaths.

`final.check` (`final-check.txt`, omen boot): 9/9 pass - the migration applied, the 196278 disables row, Omen of Clarity's
row, the five script names, 408 Implosion explosion hits and no line-of-sight failure, 296 Feral Frenzy and 80 Ravage
damage calculations, 20 Felguard Legion Strikes.

## Open, by damage lost

1. Diabolist hero talents (23 k/s of retail's Demonology; Overlord, Mother of Chaos, Pit Lord, Ruination, Infernal Bolt,
   Abyssal Dominion) are not implemented.
2. Burning Cleave hits 12.8 a minute against retail's 34.5: retail's Tyrant strikes both twins (2 targets a swing).
3. Fel Firebolt per hit 4.0 k against a retail mix of 7 k (To Hell and Back imps 10.0 k); guardian damage is not in DmgCalc.
4. Feral energy: Swipe-built combo points (retail 17 Swipes a minute), Predatory Swiftness 69369 (retail 23/min, ours
   none), Ravage from Killing Strikes 441824 and Claw Rampage 441835.
