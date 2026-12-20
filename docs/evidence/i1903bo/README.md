# i1903bo: orb ring at the tank, guard casters, kick order, facing at the cast (item 1903)

Base: `bots` 9ab3d2c5d42 (the carry lane) + slice/i1903bl's nine commits (ef6b178312e..040eb19db33) cherry-picked on top.
Staging: `../i1903ai/den-key2.stage` (+2) and `../i1903bk/den-key5.stage` (+5), two copies each per round (`--suffix`), four
concurrent organic keystone runs from the first pull through The Hoardmonger. Raw windows: `RAW-WINDOWS.md`.

## Reference reads

- **Orb ring centre** (`ref_orb_ring.py` -> `ref-orb-ring.txt`, retail +9 Ascendant DrWQRX8f2Hktv76Y#23): orbs carry no position
  in the log (only one finished Cosmic Ascension has one), so each wave is read at the moment its Unstable Power is removed. Three
  waves are removed whole (8-10 at once) by the Guardian tank's Incapacitating Roar (10 yd round the druid) while the tank stood
  5.0, 9.6 and 1.5 yd from the party's centroid and other members 20-38 yd off it (wave 947.7 s: Hunter 38.4, Elemental 23.1,
  Unholy 20.8 yd): the ring lies within 10 yd of the tank, not of the party's centre. No public source states the anchor
  (`tools/research` run 20261220T163512Z: wiki, wowhead affix 148 / spells 461904, 461895, WowCarry - "around the encounter space").
- **Where retail fights casters** (`ref_caster_reach.py` -> `ref-caster-reach.txt`, +2..+5 runs 24748409 27453127 25942770
  27421393; caster position from its own casts' and the members' hits' resources, members from their casts and hits):

  | cast | begun | nearest member (median) | tank | nearest melee dps | nearest > 10 yd | caster moved since first seen |
  |---|---|---|---|---|---|---|
  | Healing Breeze 1297696 | 24 | 3.1 yd | 5.1 | 3.7 | 3 (0.13) | 16.1 yd |
  | Earth Bolt 1241214 | 72 | 4.2 yd | 5.4 | 6.5 | 18 (0.25) | 12.7 yd |

  The Earthwhisper Tender casts with a member (melee or tank) next to it; i1903bl's uncovered casts were 29-46 yd from every
  member. Ours (`enemy_cast_begin` with the new position fields): the Tender is a SmartAI chaser (motion CHASE) that stops to
  cast while it follows a tank that keeps walking (hold spot, chained pulls): at the cast its victim was 15-45 yd away.

## Changes

1. **Orb ring round the tank** (`XalatathBargain.cpp`, `FindTank`): the wave's ten spots are laid round the party's tank (a
   member whose specialization has the tank role), else the fighter; Voidbound's emissary uses the same lookup.
2. **Guard casters** (target lane, `BotAITargetOrders.cpp` / `BotTargetPlanner.cpp`, `UnitKind::Guard`, `TargetRole::Guard`):
   in a trash fight (no encounter policy, no carry boss), a creature fighting the party whose SmartAI casts or creature spells
   include a cast-bar heal, crowd control or hurting channel (`BotRotationMgr::GuardCasts`, `OpenCastKickDanger` <= 3) gets
   the nearest melee dealer with an interrupt from its first moment in the fight; the dealer on it keeps it while it lives; a
   creature the carry holds is left to the carry. Rounds 1-3 gave the guard only once no member but the healer stood within
   8 yd of the caster (round 3: casts began while the guard walked in). Data-driven (the spell data and the SmartAI cast list), no per-dungeon code. Rows
   `Group.controller.guard_caster` (covered / uncovered / held) and the per-entry `Guard casts of creature ...` line.
   Den of Nalorakk: Earthwhisper Tender (Healing Breeze) and Spirit of Hunger (1238687) are guard casters; Thornclaw Gatherer
   and Starvation Effigy are not.
3. **Kick order** (`BotKickPlanner.cpp` `InRangeBefore`, `Config::HealerMaxDanger`): of the kickers in range, a non-healer
   first, then the shorter reach, then the fewer kicks fired or landed in the lane's records (KeepMs), then rank. Rank is guid
   order (the stage's creation order), so the Outlaw (created last) was the last melee kicker asked on every cast. The
   healer is asked only for casts of danger 1-3 (heal, crowd control, deadly): retail healers kick 1-3 times a run.
4. **Facing at the cast** (`Spell::prepare` -> `BotAI::FaceBeforeCast`): a bot's spell with `SPELL_FACING_FLAG_INFRONT` whose unit
   target is not in front turns the bot to it before `CheckCast`, unless crowd control holds it. A turn at the rotation's cast
   site (round 1's build) left Rip/Rake refused (24 / 15 in round 1): something between the rotation's turn and the check
   turned the bot back.
5. **Telemetry**: `Combat.timeline.enemy_cast_begin` carries the caster's position, nearest player and distance, victim and
   distance, distance from home and motion type.
6. **Offline tests** (tests/game, Catch2 stand-in, built in the slice builder: `offline-kick-tests.sh`,
   `offline-target-tests.sh`): BotKickPlanner 17 cases / 95 assertions, BotTargetOrders 26 cases / 178 assertions, 0 failed
   (`offline-tests.txt`), including the new guard and kick order cases.

## Check

Four rounds, one build each, two +2 and two +5 copies per round (`roundN-report.txt` from `round_report.py`,
`kicks-stops-roundN.txt` from `../i1903bl/slice_kicks.py`, `check-roundN.txt` from `orbs.check`, `encounter-rN-*.txt|json`,
`pooled-rounds1-4.txt`). Per cast, first pull through The Hoardmonger, +2 / +5:

| round (build) | Healing Breeze kicked (retail interrupted 0.56) | HB not went off (retail 0.84) | Earth Bolt kicked (0.38) | EB not went off (0.66) | HB caster > 10 yd from every member (retail 0.13) |
|---|---|---|---|---|---|
| i1903bl pooled 1-5 | 0.53 / 0.44 | 0.59 / 0.56 | 0.49 / 0.48 | 0.63 / 0.62 | - |
| 1 (6c14774b59c) | 0.73 / 0.64 | 0.73 / 0.91 | 0.68 / 0.33 | 0.79 / 0.56 | 0.45 / 0.40 |
| 2 (7461ed77ca9) | 0.70 / 0.57 | 0.80 / 0.71 | 0.56 / 0.60 | 0.76 / 0.74 | 0.30 / 0.43 |
| 3 (b8595ab478b) | 0.42 / 0.50 | 0.58 / 0.50 | 0.48 / 0.51 | 0.57 / 0.78 | 0.64 / 0.38 |
| 4 (d1e9ced8e9e, final) | 0.80 / 0.82 | 0.80 / 0.91 | 0.54 / 0.59 | 0.71 / 0.73 | 0.50 / 0.27 |
| pooled 1-4 | 0.65 / 0.65 (n 43 / 37) | 0.72 / 0.78 | 0.56 / 0.50 | 0.70 / 0.70 | - |

Insatiable Hunger 1238801: never kicked (as retail); not went off pooled 0.87 / 0.63 (retail 0.52; i1903bl 0.86-0.90).

| round | orbs (whole runs, +5) destroyed / finished | Gift x3+ lines | orbs.check | facing refusals (Rip / Rake) | trash kicks: healer share, Outlaw share | Hoardmonger kills (s), deaths |
|---|---|---|---|---|---|---|
| i1903bl round 5 | 94 / 5 | 1 | 3/5 | 13 lines (Pummel, Rip, Rake) | 0.19 (round 2), Outlaw least | 35.0, 33.3, 40.6, 43.7; 0 |
| 1 | 91 / 9 | 4 | 3/5 | 24 / 15 | 0.25, 0.14 | 35.0, 32.8, 46.8, 45.2; 0 |
| 2 | 95 / 5 | 1 | 3/5 | 0 / 0 | 0.17, 0.12 | 33.8, 36.1, 51.7, 55.1; 0 |
| 3 | 87 / 3 | 0 | 5/5 | 0 / 0 | 0.10, 0.17 | 34.0, 34.1, 47.6, 40.2; 0 |
| 4 | 78 / 2 | 0 | 5/5 | 0 / 0 | 0.10, 0.14 | 34.1, 32.8, 44.3, 43.0; 0 |

Round 4 trash kicks per member (all four copies): Feral 26 (0.30), Arms 21 (0.24), Brewmaster 19 (0.22), Outlaw 12 (0.14),
Restoration 9 (0.10); retail +24 Brewmaster 13 (0.28), Outlaw 11 (0.23), Arms 11 (0.23), Feral 9 (0.19), Restoration 3 (0.06).
Healing Breeze has 7-11 begun casts per key a round, so one round's share moves by 0.1-0.2 between rounds of one build.

## Still open

- **Healing Breeze reach**: the guard closes most of the gap (pooled not went off 0.72 / 0.78, round 4 0.80 / 0.91 vs retail
  0.84; i1903bl 0.56-0.59), but 0.27-0.50 of the casts still begin with every member more than 10 yd off (retail 0.13): the
  Tender's first casts come while its guard walks in from the pull (the pack is pulled from 30-40 yd and the tank walks on).
  A pull that draws the casters in (line of sight) is the pull lane's, not done here.
- **Earth Bolt over-kicked**: kicked 0.50-0.56 vs retail interrupted 0.38 (not went off 0.70 vs 0.66): retail lets Earth Bolt
  through when the kick is needed for Healing Breeze; the healer is now kept off it (danger 4), the melee still kick it.
- **Outlaw kicks least** among the melee (0.12-0.17 vs retail 0.23): with the recent-kicks order it gets as many kick orders as
  the others (round 2: 39), but refuses 12-17 of them `range` at its acknowledgement - it walked off the caster between the
  plan and its tick (its own melee spot and side moves, and a guard order on another caster).
- **Orbs**: round 3-4 87/3 and 78/2, Gift x3+ 0, orbs.check 5/5; the finished orbs are a wave's last two to three (summoned 3-4 s
  in) after the area stop spent on the first seven (round 2, instance 11). The ring centre is the tank by the retail removal
  read; no retail orb position exists to set the radius.
- **Insatiable Hunger**: never kicked (as retail); our Starvation Effigies die mid-cast more often than retail's.
- Round 3's +5 copy p fought The Hoardmonger with 1 target (route 14 not carried into the boss): the carry lane's, not looked at.
- The offline tests build with `offline-*-tests.sh` in the slice builder (Catch2 stand-in from i1903bj's raw windows,
  `/home/accoleon/wowmidnight-runtime/evidence/i1903bj/catch2/tc_catch2.h`, copied to `/tmp/tc_inc` in the builder).
