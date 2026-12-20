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
   include a cast-bar heal, crowd control or hurting channel (`BotRotationMgr::GuardCasts`, `OpenCastKickDanger` <= 3) and that
   no living member but the healer stands within 8 yd of (body) gets the nearest melee dealer with an interrupt; the dealer on
   it keeps it while it lives. Data-driven (the spell data and the SmartAI cast list), no per-dungeon code. Rows
   `Group.controller.guard_caster` (covered / uncovered / held) and the per-entry `Guard casts of creature ...` line.
   Den of Nalorakk: Earthwhisper Tender (Healing Breeze) and Spirit of Hunger (1238687) are guard casters; Thornclaw Gatherer
   and Starvation Effigy are not.
3. **Kick order** (`BotKickPlanner.cpp` `InRangeBefore`): of the kickers in range, a non-healer first, then the shorter reach,
   then the fewer kicks fired or landed in the lane's records (KeepMs), then rank. Rank is guid order (the stage's creation
   order), so the Outlaw (created last) was the last melee kicker asked on every cast.
4. **Facing at the cast** (`Spell::prepare` -> `BotAI::FaceBeforeCast`): a bot's spell with `SPELL_FACING_FLAG_INFRONT` whose unit
   target is not in front turns the bot to it before `CheckCast`, unless crowd control holds it. A turn at the rotation's cast
   site (round 1's build) left Rip/Rake refused (24 / 15 in round 1): something between the rotation's turn and the check
   turned the bot back.
5. **Telemetry**: `Combat.timeline.enemy_cast_begin` carries the caster's position, nearest player and distance, victim and
   distance, distance from home and motion type.
6. **Offline tests** (tests/game, Catch2 stand-in, built in the slice builder: `offline-kick-tests.sh`,
   `offline-target-tests.sh`): BotKickPlanner 16 cases / 90 assertions, BotTargetOrders 26 cases / 178 assertions, 0 failed
   (`offline-tests.txt`), including the new guard and kick order cases.

## Check

ROUND_TABLE

## Still open

STILL_OPEN
