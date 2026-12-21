# i1903cl: the Brewmaster's gather kit at the +24 first gather (item 1903)

Base: bots d4cfa71404e (waves 1), then rebased on i1903ck (bots 3af1f02b74c) for waves 2-4. Staging: i1903ch's
`den-key24.stage` / `den-key2.stage` as is, fresh suffixes, no GM command. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1
(window 1 = the first gather, chain 12, fight 16-31 s; window 2 = route pull 10's gather, chain 21, 107-122 s).
Baseline: i1903ch (`../../../docs/evidence/i1903-tankgather24/` of the root repo, `tank-gather.md`).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 3 | 801f769a963 (gather kit, before ck) | ua-ui | uj |
| 2 | 5 | da7eb0d2340 (rebased on ck; `enemies_in_front` on `PackShapes`; Keg Smash / Harmonic Surge cluster pick at the stand) | va-vi | vj |
| 3 | 7 | d6b46ed83c8 (gather Keg Smash at the untagged cluster: off the threat list) | wa-wi | wj |
| 4 | 9 | feedc5bb31c (untagged = no threat from the tank) | xa-xi (window 1 only) | - |

Readers (copied from `i1903-tankgather24`): `ours_tank.py DB LABEL OUT.json RUN CHAIN`, `analyze.py REF.json OURS.json[,..]
OUT.txt [--timeline SUFFIX]` with the reference JSONs `ref-w1.json` / `ref-w2.json` of `$RUNTIME_ROOT/scratch/i1903-tankgather24/`
(`ref_tank.py`). Tables in `tables/` (`waveN-w1.txt` chain 12, `waveN-w2.txt` chain 21, `pooled-*`, `baseline-ch-w1.txt`,
`waveN-chainNN-parties.txt` stand / death per party). audit24 (`../../../docs/evidence/i1903-audit24/` of the root repo,
`extract_ours.py` filtered per run) in `audit-w1/`, `audit-w2/`, `audit-w3/`, `audit-all/`.

## Changes

| layer | change |
|---|---|
| walk (`BotAIEncounterWalk.cpp`, `BotGatherKit.h`) | gather walk with creatures drawn: Roll on a creature attacking the tank within 8 yd (`heels`), or a leg of 20 yd+ at most every 3 s (`long_leg`); one charge kept until the walk back (`kept_for_regroup`); Tiger's Lust only with 2+ attackers within 12 yd (`pack`) or on the walk back (`regroup`), never on the walk to the first pack. `walk_ability` line and `move_ability` row carry `pace heels pack regroup` |
| party speed (`UseGatherWalkAbility`, regroup passed from `BotPullApproachOrders.cpp`) | the Feral's Stampeding Roar as the tank sets out (out of combat, within 15 yd, walk 15 yd+); the Shaman's Wind Rush Totem 6 yd ahead of the tank on the walk back. `gather_speed` line / `Combat.encounter.gather_speed` row |
| stops (`BotRotationMgrKick.cpp`) | the tank drawing a gather (`PullGatherPhase` 1) gets no stop order (Paralysis, Leg Sweep) |
| gates (`BotRotationMgr.cpp`, `dsl_vocab.py`) | `enemy_cluster(radius, range[, untagged])` pointer + `enemy_cluster_count`: the fighting enemy in range and sight whose radius circle holds the most fighting enemies (untagged: only those with no threat from the bot); `enemies_in_front(range[, cone])`: the most enemies one of the bot's shapes strikes at its facing (`BotPackFacing::Struck` over `BotAI::PackShapes` and the given cone) |
| `268_brewmaster.dsl` | gather: Keg Smash at `enemy_cluster(8, 15, 1)`, else `enemy_cluster(8, 15)`; Breath of Fire, Spinning Crane Kick, Tiger Palm wait for `enemies_in_front(8) >= 3`; Purifying Brew on Heavy Stagger only; Fortifying Brew (deadly), Celestial Infusion, Celestial Brew, Black Ox Brew, Expel Harm at 35% (was 50%); Leg Sweep `pull_gather != 1`. Stand: Keg Smash at `enemy_cluster(8, 15)` before the victim; the combo Tiger Palm with Potential Energy at `enemy_cluster(8, 5)` (Harmonic Surge) |
| tests | `tests/game/BotGatherKit.cpp` (cluster pick, untagged count, dash and speed pace, front count with `BotPackFacing::Struck`) |

Expel Harm's sphere collection needs no sphere read: since i1903ch every Gift of the Ox sphere heals as it spawns.

## Results, window 1 (first gather, chain 12)

| | reference | ch baseline | w1 | w2 | w3 | w4 | pooled 36 |
|---|---|---|---|---|---|---|---|
| tank speed in the gather, yd/s (median) | 11.8 | 6.9 | 10.9 | 8.2 | 10.5 | 11.1 | 10.6 |
| first tag -> stand, s | 10.4 | 17.7 | 18.6 | 20.7 | 18.1 | 17.5 | 18.1 |
| mitigation and control casts /s | 0.13 | 0.60 | 0.32 | 0.26 | 0.27 | 0.23 | 0.27 |
| Keg Smash new creatures per cast | 3.0 | 1.82 | 1.62 | 1.44 | 1.27 | 1.56 | 1.47 |
| Breath of Fire casts per party / new per cast | 1 / 1.0 | 1.8 / 0.63 | 0.1 / 4.0 | 0.2 / - | - | 0.1 / 1.0 | |
| tank health at the stand (median) | 68% | 48% | 57% | 61% | 47% | 44% | 51% |
| first-gather losses (no stand) | - | 3/15 | 1/9 | 2/9 | 0/9 | 2/9 | 5/36 |
| landed swings on the tank while moving /s | 0.38 | 0.33 | 0.27 | 0.29 | 0.23 | 0.14 | 0.24 |
| healer on the tank, k/s | 19 | 8 | 9 | 16 | 9 | 6 | 10 |
| peel-off (member, creature) melee pairs per party | 0 | 0.9 | 1.8 | 0.9 | 0.9 | 0.9 | 1.1 |

Casts per party in the gather (w2, `wave2-w1.txt` 1b): Purifying Brew 1.9 (ch 3.3), Celestial Infusion 0.56 (1.3), Fortifying
Brew 0.67 (~1), Black Ox Brew 0.33 (0.8), potion 0.89, Leg Sweep 0 (1.0), Paralysis 0 (0.7-0.9), Expel Harm 0.11 (1.8),
Breath of Fire 0.22 (1.8). The remaining defensives are the 35% step: they come after the `tank_health` chain stop
(timelines `wave1-w1.txt` ua at 18.4 s, uf at 14.1 s with the tank at 31%). Ring of Peace (1.0) is the `GatherRing` lane.

Movement (`wave2-w1.txt` section 7): Roll -2.7 (the out-of-combat charge above 2), 0.0 and +1.0 from the first tag, then the
kept charge until +9 to +21 s; Tiger's Lust +9.4 (reference +6.6); Stampeding Roar at every gather start (10 `gather_speed Stampeding Roar` lines in wave 4's boot, one per gather start;
0 Wind Rush Totem casts, see below).

## Results, window 2 (route pull 10's gather, chain 21)

| | reference | cc+cf baseline | w1 (5) | w2 (9) | w3 (8) |
|---|---|---|---|---|---|
| tank speed yd/s | 10.9 | 7.0 | 6.8 | 10.5 | 8.6 |
| first tag -> stand, s | 7.2 | 13.2 | 15.0 | 9.2 | 10.3 |
| mitigation and control /s | 0.20 | 0.20 | 0.05 | 0.07 | 0.05 |
| Keg Smash new per cast | 3.33 | 1.86 | 1.70 | 2.13 | 2.53 |
| tank health at the stand | 62% | - | 52% | 53% | 44% |
| peel pairs per party | 0 | - | 1.4 | 1.3 | 1.8 |

## Route and party

| | w1 | w2 | w3 |
|---|---|---|---|
| route pull 10 reached (chain 21 begin, after the first wipe's recovery) | 5/9 | 9/9 | 8/9 |
| audit24 party ratio (/cs) | 0.83 | 0.90 | 0.94 (`audit-all`: runs 3 and 5 pooled, 0.85) |
| +2 copy | uj alive, route pull 10 | vj alive, route pull 16 | wj alive, route pull 12 |

Every +24 party's first wipe is still route pull 1 (the first gather's stand): the tank dies 25-80 s after the stand
(`waveN-chain12-parties.txt`), as in i1903ch.

## Still open

- **Walk length.** The tank walks at 10.6 yd/s against 6.9, but first tag -> stand stays 18 s (reference 10.4): the
  Earthwhisper Tender is still drawn at leg 1 (Earth Bolt 62-75k/s on the tank, the largest source) and the `tank_health`
  stop and regroup decide the walk's end. Both are i1903ci's (draw order, stops).
- **Keg Smash tags per cast** did not rise in window 1 (1.27-1.62 against 1.82): the cluster pick aims at drawn creatures,
  which are mostly tagged already; the untagged variants (w3 threat-list, w4 no-threat) did not change it. In window 2
  it rose to 2.13-2.53 (reference 3.33).
- **Roll pacing**: the kept charge leaves no Roll between +1 and +9 s from the first tag (reference +4.5), and Tiger's Lust
  waits to +9.4 s (reference +6.6). The tank speed per wave varies 8.2-11.1 yd/s.
- **Wind Rush Totem**: the staged Restoration Shaman (`den-key24.stage` talents) has no Wind Rush Totem trait (no
  `character_trait_entry` 101976/127058 among its 85), so the walk-back order never casts; the reference's 28.7 s Wind Rush
  Totem needs the talent string checked.
- Peel pairs (0.9-1.8 per party: the Outlaw tagger and Arms reached before the stand) and the tank's death after the stand
  are unchanged.
