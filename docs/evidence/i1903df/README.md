# i1903df: Feral area damage against the +24 reference Feral (item 1903)

Base: bots b8da00ee6b4. Staging: `../i1903cx/den-key24.stage` as is, fresh suffixes (wave 1 wa-wi, wave 2 xa-xi), no GM command.
Reference: mplus-ref 26582959 (Rq8vjW6TXLaMwYPA#1), fight 0-270 s. Baseline: i1903dc wave 3 (va-vi).

Readers: `audit7.py` (`mplus-compare audit` with the per-ability tables cut to the 1-s bins with 7+ targets), `cover7.py`
(targets per 7+ bin and the share ticked by Rip/Rake/Dreadful Wound/Tear), `ref_feral.py` / `ref-feral.txt` (the reference
Feral's direct/tick hits per ability and its cast sequence), `ref_ticks.py SPELL FROM TO` (per-target tick times in the reference).

## Mechanics (DB2 against the reference, wave 1 whole run)

| proc | DB2 | ours per hit | reference per hit | finding |
|---|---|---|---|---|
| Rampant Ferocity 391710 | bite/Ravage: every enemy within 8 yd of the target x combo points, up to +100% with extra Energy, sqrt beyond 5 | 68.6k (7+) | 60.4k | per DB2; 7+ ratio 1.14 = sqrt(5/8.9)/sqrt(5/11.5) |
| Frantic Frenzy 1244079 | 5 strikes, each every enemy within 8 yd of the struck one; bleed 6 s / 2 s (Circle of Life and Death -20%) | direct 8.5k, tick 62k | direct 6.7k, tick 64k | per DB2; the reference gets 8 ticks per target (0.79 s period under lust, potion and trinket at 37 s) against our 4 (1.1 s) |
| Dreadful Wound 441812 | per Ravage hit, 6 s / 2 s (label 3345 exempt from Circle), Aggravate Wounds +0.6 s per Energy cast | 30.9k, 2.0 s | 30.0k, 2.0 s | per DB2; 3.0 ticks per Ravage hit ours, 3.35 reference |
| Tear 391356 | 20% of the new Rip's damage over 8 s, a running Tear's rest added | 12.8k | 16.6k | per DB2; lower per tick when the refreshed Rip carries fewer ticks |
| Rip 1079 (Primal Wrath) | 2 s x (1 + points), 9.6 s at 5 points with Circle | 34.4k, 1.1-1.2 s | 34.1k, 1.2 s (0.8 s in lust) | per DB2 |
| Apex Predator's Craving 391882 | 4% per Rip tick | 426 procs / 11226 ticks = 3.8% | - | per DB2 (procs while one is up are lost) |
| Ravage 441585 | 5% per auto attack, +30% Limb from Limb; first Tiger's Fury in combat | 603 Ravages / 10448 swings | 22 / 276 | in range |
| Unseen Swipe 1263908 | Swipe nearby, reduced beyond 5 | 38.5k | 23.7k | fewer targets, less reduction |

No mechanic is missing or wrong; no spell script or `spell_proc` change. Stage: the Feral gets the reference talent string
(stage summary `talents 82/82`; `talent-audit --stage`: 104 spells, Druid of the Claw with Ravage, Dreadful Wound, Rampant
Ferocity, Frantic Frenzy, Unseen Predator 4, Rip and Tear, Double-Clawed Rake, Circle of Life and Death).

## Rotation changes and results

Wave 1 (82392636316): Primal Wrath when half the enemies within 8 yd lack a Rip with > 2.9 s left, Rakes capped at four raked
enemies in a pack, Frantic Frenzy inside Tiger's Fury, new `has_my_aura(id, ms)`.
Wave 2 (66b93e31fac): Primal Wrath when three or more (or half) have <= 4.5 s, Rake cap removed, Frantic Frenzy kept.

| | baseline (va-vi) | wave 1 (wa-wi, 30 min) | wave 2 (xa-xi, 25 min) | reference |
|---|---|---|---|---|
| Feral /cs whole run (ratio) | 340.7k (0.28) | 351.4k (0.29) | 336.5k (0.27) | 1.23M |
| Feral /s at 7+ targets (ratio) | 892.8k (0.59) | 885.8k (0.59) | 1.07M (0.71) | 1.51M |
| party ratio | 0.42 | 0.43 | 0.42 | |
| 7+ bins; targets per bin | 138; 8.46 | 203; 8.85 | 114; 8.59 | 161; 11.53 |
| Rip / Rake / Dreadful Wound / Tear share of targets ticked (7+) | 0.72 / 0.65 / 0.57 / 0.63 | 0.65 / 0.35 / 0.39 / 0.56 | 0.77 / 0.64 / 0.63 / 0.64 | 0.94 / 0.29 / 0.82 / 0.69 |
| wipes per party (max) | 0.22 (1) | 0.89 (3) | 0.44 (1) | |

Per ability at 7+ targets, /s ratio to the reference (casts a minute ours / reference):

| ability | baseline | wave 1 | wave 2 |
|---|---|---|---|
| Rip 1079 | 0.50 | 0.41 | 0.54 |
| Rampant Ferocity 391710 | 0.43 | 0.64 | 0.66 |
| Frantic Frenzy 1244079 | 0.23 (61 hits/cast) | 0.63 (89) | 0.79 (82) |
| Dreadful Wound 441812 | 0.53 | 0.37 | 0.61 |
| Unseen Swipe 1263908 | 0.74 | 0.88 | 0.74 |
| Tear 391356 | 0.55 | 0.34 | 0.53 |
| Swipe 106785 | 0.37 (10.9 / 18.3) | 0.66 (17.7) | 0.25 (6.8) |
| Ravage 441591 | 0.54 (6.1 / 7.5) | 0.54 (4.1) | 0.85 (6.3) |
| Primal Wrath 285381 | 1.46 (13.9 / 7.5) | 0.96 (9.2) | 1.35 (12.1) |
| Ferocious Bite 22568 | 0.69 (7.8 / 12.7) | 0.88 (11.2) | 0.79 (9.0) |
| Rake 155722 bleed | 1.44 (Rake 17.8 / 9.7) | 0.69 (8.6) | 1.46 |

Whole-run tables: `w1-audit.txt`, `w2-audit.txt`; 7+: `w1-audit7.txt`, `w2-audit7.txt`; wipes and deaths: `w1-capacity.md`,
`w2-capacity.md` (wave 2 read at 25 min). The 7+ sample is small (114-203 bins over nine Ferals, almost all in the first gather).

## Still open

- The whole-run gap (0.27-0.29) is pack size: our Feral damages 2.6-2.8 targets a second against the reference's 10.0.
- Wave 1's Rake cap moved Rake to Swipe as the reference does (Swipe 17.7 / 18.3) but lost as much bleed as Swipe gained; with
  the cap removed (wave 2) Swipe falls to 6.8 casts a minute at 7+.
- Frantic Frenzy ticks: the reference's burst (Incarnation, Tiger's Fury, lust, Potion of Recklessness, Voracious Heart all at
  36.0 s) doubles the bleed tick rate; ours aligns them less often.
