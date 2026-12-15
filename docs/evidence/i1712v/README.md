# Item 1712: Feral Druid on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712v`, base bots cf5a9fcdf5 (holds i1712e, i1712n, i1712s). Each wave is four raids at once composed by `mkwave.py`
(two-letter suffixes): vNkX three times (one Feral each) + YrXcwT3CxzbGtPQg#6 (`finder 3316`, `cleared 3470`,
`worldstate 31740 5`); the final waves add two Nek'zali raids (`3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage`, one Feral
each). Each wave's bots were logged out (`park-*.stage`) before the next restart.

| wave | build | Twin Fangs pulls (Feral in) | Nek'zali |
|---|---|---|---|
| before | cf5a9fcdf5 | 1 2 3 4 (1 2 3) | - |
| after | 3e5186a717 (+ int duration fix = 73194f599f): Primal Wrath, Soul of the Forest, Berserk, Primal Fury, Killing Strikes, rotation | 5 6 7 8 (5 6 7) | - |
| final | e93dc2f090: + Frantic Momentum, Sudden Ambush, Apex Predator's Craving charges, Claw Rampage, Savage Fury | 9 10 11 12 (9 10 11) | 13 14 |
| final2 | dd05a241f5: + Sabertooth, Rampant Ferocity, Dreadful Wound | 15 16 17 18 (15 16 18) | 19 20 |

Files: `pulls.txt` (`pulls.py`), `feral-abilities.txt` (`spec_abilities.py`: per Feral k/s, hits/min, per hit, crit %,
casts/min), `feral-abilities-nekzali.txt`, `feral-auras.txt` (`auras.py`: the Feral's own auras, applications/min,
refreshes/min, uptime %, beside the reference's `player_buffs`), `retail-feral.txt` (retail Druid-Feral per ability from
`retail-events-*.json`), `retail-casts-feral.json`, telemetry per pull `<wave>-enc<N>.txt|json` (`telemetry encounter N
--ref`), `final.check`.

## Per ability (retail Druid-Feral 1, 205 k/s; ours per Feral, pooled over 3 Ferals)

| ability | retail k/s, hits/min, per hit | before | final2 | cause | fix |
|---|---|---|---|---|---|
| Rip 1079 | 43.3, 97.0, 26.8k | 12.4, 41.2, 18.1k | 28.9, 80.9, 21.4k | Primal Wrath 285381 had no script: effect 1 (Rip for 2 s x (1+CP)) never applied Rip, effect 0 was 1-CP damage | `spell_dru_primal_wrath`: damage x (1+CP), Rip on each enemy hit at 2 s x (1+CP) (DURATION_PCT on Rip's 4 s base) |
| Primal Wrath 285381 | 7.7, 13.9, 33.2k; 7.1 casts/min | 0.8, 9.0, 5.2k | 3.8, 7.6, 30.1k; 4.3 casts/min | same | same; rotation casts it on 2+ enemies near the target when the target's or a boss's Rip has 6.5 s or less |
| Ravage 441591 | 19.8, 9.7, 121.9k | 6.2, 3.3, 114.4k | 13.5, 6.3, 127.7k | Killing Strikes 441824 never procced (client row 101 %, no cooldown: no generated proc entry) and had no combat-start Ravage; Claw Rampage 441835 had no script | spell_proc row + `spell_dru_killing_strikes` (441825 on Ravage; 441827 on entering combat, the first Tiger's Fury spends it for Ravage 441585); `spell_dru_claw_rampage` |
| Dreadful Wound 441812 | 14.3, 45.7, 18.7k | 0 | 4.7, 14.8, 19.0k | no script for 441809 | `spell_dru_ravage_dreadful_wound`: each enemy Ravage strikes bleeds. Aggravate Wounds 441829 (extension by Energy attacks) not done |
| Rampant Ferocity 391710 | 9.4, 8.6, 65.2k | 0 | 6.9, 9.1, 45.5k | no script for 391709 | `spell_dru_ferocious_bite_secondary`: 391710 x CP on every other enemy within 8 yd of the bite's target |
| Rake 155722 | 23.7, 60.7, 23.4k | 11.1, 31.0, 21.5k | 16.3, 48.5, 20.1k | rotation: `own_aura_up(1822)` read a self aura (never up), Rake spammed on the target only (14.7 casts/min) | Rake on the target and on every boss at 4.5 s left (8.6 casts/min, retail 8.2) |
| Swipe 106785 | 12.4, 32.2, 23.0k; 17.2 casts/min | 4.2, 7.1, 35.1k; 3.6 | 6.5, 21.2, 18.4k; 12.4 | rotation ordered it under Rake, Ferocious Bite, Moonfire; (hypothesis, not measured: `enemies_within(8)` visits grid cells within 9.5 yd of the druid while the twins' centres are 29 yd away) | `target_enemies_within(8) >= 2` (counted round the target) and Swipe above Shred below 5 CP |
| Feral Frenzy 274838 | 17.2, 27.3, 37.7k | 6.5, 16.0, 24.3k | 14.3, 23.2, 37.1k | cast at any combo points; per hit gained from the other fixes (Savage Fury, Frantic Momentum haste, Sabertooth) | at 2 or fewer combo points |
| Ferocious Bite 22568 | 10.0, 6.0, 100.4k; 3.75 casts/min | 16.2, 11.9, 81.7k; 10.9 | 8.3, 5.8, 85.3k; 4.7 | Apex Predator's Craving 391882 (ProcCharges 1, spell modifiers only) had no proc entry: never spent, 15 s of free bites (36.7 % uptime, retail 7.4 %) | spell_proc row (cast phase, REQ_SPELLMOD, 1 charge): 5.8 % uptime |

Self auras (`feral-auras.txt`, before -> final2, retail): Frantic Momentum 391876 uptime 95.1 % -> 40.0 % (42.3 %): 391875 procced
on every melee ability, now `spell_dru_finisher_chance_per_combo_point` (3 % per combo point of a finisher); Sudden Ambush
1244483 61.3 % -> 5.4 % (20.8 %, 6.0/min; ours 1.9/min): never spent (same spell-modifier charge defect), now spent and 6 %
per combo point; Savage Fury 449646 0 -> 27.1 % (26.5 %); Killing Strikes 441825 0 -> 41.3 % (59.9 %); Ravage 441585
2.5 -> 4.5 applications/min (7.5). Primal Fury 159286 (client flags: melee/harmful ability, any hit) now procs on a critical
strike of a cast combo point generator only (spell_proc HitMask 2 + `spell_dru_primal_fury`). Soul of the Forest 158476 refunds
2 Energy per combo point (114113) on Ferocious Bite, Ravage, Rip, Primal Wrath, Maim. Berserk 106951 effect 1 adds a combo point
to Shred, Rake, Swipe, Brutal Slash, Moonfire. Sabertooth 202031 puts 391722 (6 % per combo point) on the bite's target.

Lead 2 (Predatory Swiftness): 69369 is retail's 23/min buff from 16974, which is not in the staged talent export's traits
(`character_trait_entry` of Vlunou*, 76 entries) and not known; it gives Regrowth/Entangling Roots only, no damage.

## Pulls (`pulls.txt`; vNkX 160.2 s, 3418.1 k/s)

| enc | wave | kill s | raid k/s | vs vNkX | Feral k/s | deaths |
|---|---|---|---|---|---|---|
| 1 | before | 203.5 | 2695.2 | 0.79 | 101 | 0 |
| 2 | before | 211.9 | 2588.3 | 0.76 | 90 | 0 |
| 3 | before | 208.5 | 2630.7 | 0.77 | 85 | 1 |
| 4 | before (YrXc) | 201.9 | 2716.6 | 0.79 | - | 0 |
| 15 | final2 | 206.5 | 2657.2 | 0.78 | 134 | 0 |
| 16 | final2 | 207.3 | 2646.4 | 0.77 | 126 | 1 |
| 17 | final2 (YrXc) | 206.5 | 2657.3 | 0.78 | - | 0 |
| 18 | final2 | 202.7 | 2706.9 | 0.79 | 144 | 1 |

Feral pooled k/s: before 92.1 (median 90, worst 85), after 129.8, final 122.1, final2 134.4 (median 134, worst 126); retail
205. Nek'zali (vNkX#3, 3470): final 113/117 k/s (pulls 13 14, 147.8/144.9 s, 0 deaths), final2 130/120 (pulls 19 20,
145.4/147.5 s, 0 deaths); retail Feral 201 k/s.

## Open, by damage lost (final2 vs retail)

1. Rip 14.4 k/s: per tick 21.4k vs 26.8k (Unseen Predator 1263660's Stalking Predator 1263962 / Unseen Attack and Tiger's Fury
   bleed snapshot not done), 81 vs 97 ticks/min (Primal Wrath 4.3 vs 7.1 casts/min: combo points short).
2. Dreadful Wound 9.6 k/s: Aggravate Wounds 441829 (each Energy attack extends it) not done; 14.8 vs 45.7 ticks/min.
3. Combo points: Overflowing Power 405189, Coiled to Spring 449538 (retail 16.5/min), Panther's Guile 1280316 not done;
   finishers 13.4/min vs retail 16.5.
4. Rake 7.4 k/s, Swipe 5.9 k/s: Swipe 12.4 vs 17.2 casts/min (Energy), Clearcasting uptime 8.6 % vs 57.8 % (spent at once).
5. Active time 82 % (telemetry) vs retail 97.6 %.
