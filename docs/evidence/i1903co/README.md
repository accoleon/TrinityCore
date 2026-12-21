# i1903co: the combined build at +24, measured against the reference (item 1903)

Staging: i1903cl's `den-key24.stage` / `den-key2.stage` as is (copies here), fresh suffixes, no GM command, 9 +24 parties
and one +2 copy per wave, two waves per build in one run. Reference: mplus-ref 26582959 (Warcraft Logs
Rq8vjW6TXLaMwYPA#1, +24). Every table: `tools/mplus-compare/mplus-compare` on the telemetry snapshot of the run
(`report/` = `all --out`, `<cmd>-gather1.txt` = `--window gather:1`, `<cmd>-chain21.txt` = route pull 10's gather), and
`route.py DB RUN --skip <+2 suffixes>` (route pull reached, first wipe, first-gather stand survival per party, pooled).

| set | run_id | build | +24 parties | minutes run |
|---|---|---|---|---|
| `before/` | 2 | bots 251e8201fd3 (ci, cj, ck, cl, cm landed) | ka-ki, la-li | 26 / 14 |
| `mid-ks/` | 5 | + gather Keg Smash only at an untagged cluster (reverted) | ma-mi, na-ni | 12 |
| `after-own/` | 6 | + Roll spacing, Wind Rush Totem, Elixir of Determination | oa-oi, pa-pi | 21 |
| `after/` | 8 | the same rebased on bots with i1903cn (+ a Rip and Tear change, no effect, reverted) | qa-qi, ra-ri | 21 |

## First gather and route (route.py, pooled +24 parties)

| | reference | before | after-own | after |
|---|---|---|---|---|
| first gather lost before its stand | - | 2/18 | 4/18 | 4/18 |
| first tag -> stand, s (median) | 10.4 | 15.2 | 18.0 | 17.9 |
| tank health at the stand (chain stand row, median) | 68% | 71% | 90% | 89% |
| members alive at stand +15 / +30 / +60 s (mean) | 5 / 5 / 5 | 4.56 / 3.19 / 0.00 | 4.79 / 3.14 / 0.00 | 4.29 / 2.93 / 0.36 |
| tank alive at stand +15 / +30 / +60 s | yes | 16/16, 11/16, 0/16 | 14/14, 8/14, 0/14 | 13/14, 11/14, 1/14 |
| route pull 10 reached (after the recovery) | yes | 7/18 (wave 1: 7/9) | 18/18 | 16/18 |
| top route pull (median / max) | - | 9 / 12 | 10 / 11 | 10.5 / 12 |
| first wipe at route pull 1 | no wipe | 18/18 | 18/18 | 18/18 |

+2 copies: no wipe in any build (kj 21, lj 13, oj/pj, qj/rj past route pull 10).

First wipe's cause (before, `route.txt` deaths): the stand fight. The pack loses 0 creatures in the first 15 s of the
stand and 2-5 of 17 by +30 s (+2: 9-13 by +15 s); the tank dies at +30..+50 s under 14-19 attackers at 2.1-3.6M/s
taken in its last 10 s, after 1-3 members. First deaths: the Arms Warrior in 7/16 parties (one attacker: a Territorial
Matriarch melee hit of 0.9M, Rotten Ground, Feast of Misery, Razor Dive) and the Restoration Shaman in 6/16 (i1903cn's
area).

## Tank survival at the first stand (survival --window gather:1)

| term /s | reference | before | after-own | after |
|---|---|---|---|---|
| effective health loss | 155.5k | 268.4k | 302.1k | 272.6k |
| Stagger cleared share | 0.76 | 0.62 | 0.60 | 0.63 |
| absorbs other than Stagger | 143.5k | 57.7k | 84.0k | 84.7k |
| healing received | 397.7k | 355.0k | 333.9k | 364.4k |
| tank deaths inside +29 s | 0 | 3/16 | 5/14 | 3/14 |

Elixir of Determination per proc (median): reference 1.29M, 1.38M, 0.32M; before 360k; mid 647k; after 432k.

## Gather walk (tank-gather --window gather:1)

| | reference | before | after |
|---|---|---|---|
| tank speed yd/s | 11.8 | 10.1 | 10.2 |
| chain begin -> stand, s (ours from the walk out) | 14.7 | 23.0 | 23.5 |
| mitigation/control casts /s | 0.14 | 0.18 | 0.23 |
| Roll per party / gap between gather Rolls (median) | 3 / 2.9-3.4 s | 4.22 / 7.2 s | 4.28 / 4.7 s |
| Wind Rush Totem casts on the walk back | 1 (+1.6 s after Tiger's Lust) | 0 | 4 (of ~36 gathers) |
| Keg Smash per party in the gather / first after the stand | 2 / +0.1 s | 4.33 / +5.4 s | 4.28 / +6.0 s |

Walk length: ours measures from the chain's begin (the walk out, 5.8 s to the first draw in party 3); from the first
draw ours is 14 s against the reference's 14.7 s begin -> stand. The tank_health stop ended 12 of 35 walk plans (before).

## Ranked gaps (after, `after/report/report.md`)

1. tank mitigation/control casts in the gather 0.23 /s against 0.14 (1.69x);
2. Feral stack damage 641k/s against 2.55M (0.25): Primal Wrath / Incarnation / Tiger's Fury first +11..+17 s after the stand (reference +5);
3. Feral Swipe 2.75 cpm against 14.0;
4. Arms Mortal Strike 1.14 cpm against 9.78 (the slayer_aoe list puts Mortal Strike last after Cleave, Execute and Overpower; ours Mortal Strike damage events per cast 17.4 against 1.14);
5. Earthwhisper Tender interrupted share 0.71 against 0.83 (whole run 0.28-0.30 against 0.58);
6. tank walk speed 10.2 against 11.8;
7. Restoration Acid Rain /cs 0.84; 8. Arms Execute 5.21 against 12.2 cpm; 9. Feral damage per in-combat second 0.69 (after i1903cn; 1.16 before it); Arms 1.52 (1.42 before it).

## Changes

| change | read |
|---|---|
| Roll on the gather walk: every dash at least 3 s after the last, a creature at the heels included; no charge kept for the walk back (`BotGatherKit::DashPace`, `GATHER_KEEP_FOR_REGROUP` 0) | gap between gather Rolls 7.2 -> 4.7 s (reference 2.9-3.4) |
| Wind Rush Totem on the walk back: the walk left is the tank's distance to the Shaman at the stand, the totem 6 yd toward it, the tank's own speed spells do not hold it (`GatherPartySpeed`) | 0 -> 4 casts. The task's "no talent" premise was wrong: the stage's Restoration Shaman holds Wind Rush Totem as node entry 127909 (`talent-audit --stage`, `character_trait_entry` read back); 101976/127058 are other trees' entries. The cast failed because the walk's next point was under 15 yd away |
| Elixir of Determination 455179 absorbs 30% of the damage purified in the last 10 s (`BrewmasterTalentState::RecentlyPurified`), not the last purify | median proc 360k -> 432-647k (reference 1.29M); the 10 s window fits the reference's three procs, 15 s does not |
| tried, reverted: gather Keg Smash only at an untagged cluster | 4.33 -> 0.56 Keg Smash per party in the walk, tank at the stand 69 -> 56%, mitigation casts 0.18 -> 0.25 /s (`mid-ks/`) |
| tried, reverted: Rip and Tear base points over Tear's damage done bonus and its applied tick count | Tear 18.5k / Rip 23.5k per non-crit tick after, 18.2k / 23.9k before: no effect |

## Still open

- The first stand (route pull 1) wipes 18/18 in every build: the pack lives past +30 s (2-5 of 17 dead) and the tank's
  effective loss is 1.75x. Damage at the stack: Feral 0.25, Outlaw 0.63, Brewmaster Keg Smash/Breath of Fire first +6 s.
- Tear 0.78 of a Rip tick against the reference's 0.43: not a second bonus nor the tick count; next read is the Rip
  `GetTotalTicks()` of a Primal Wrath Rip against the reference's Rip durations.
- Keg Smash tags per cast: the untagged gate starves the walk (above); the cast count is not the gap, its targets are.
- Arms Mortal Strike, Execute and Arms damage 1.52x; Discipline (no Power Word: Barrier 62618 in the stage-library
  `priest_discipline_p50` raid template) and Mistweaver parties not staged here.
