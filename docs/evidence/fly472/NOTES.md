# Item 472 - bots fly from level 10 (slice fly472)

## What was built (tree src/server/game/Bots)
- BotTravelMgr.cpp EnsureMountAbility: level>=10 bots `LearnSpell(376777)` (Skyriding Basics; log "learned skyriding").
  PlayerCondition 96927 = AuraSpellID1 404468 with AuraSpellLogic 65536 (`logic>>16` XORs the result): it is met when the
  Steady-flight aura 404468 is ABSENT, so no aura/404464 is needed (verified live: cond96927 true, aura404468 false).
- FindRidableMountSpell prefers a mount type with a flying capability the bot meets (MountTypeCanFly); ground fallback kept.
  A cached ground-only mount is upgraded (needMount re-evaluated). Mount 3363 (type 424) holds cap 494 (OrderIndex 0, flags 95, skyriding).
- BotTravelMgr::TryFlyTo (called first in BotQuestMgr::MoveToArriving): needs Bot.Travel.Fly.Enable and horizontal leg >= Bot.Travel.Fly.MinDistance (150);
  mount aura capability must have FLYING (0x2); samples the line every 25 yd (Map::GetHeight + area mount flags: any sampled area without
  AllowFlyingMounts refuses), cruise = max ground + 40 yd, vmap isInLineOfSight along the cruise segment, then a 4-point
  MoveSplineInit path (start, climb, cruise end, target) with SetFly+SetSmooth via MotionMaster::LaunchMoveSpline. Refusal => log
  "flight blocked/not allowed, ground mount: <why>" and the normal ground MovePoint (retry after 30 s).
- Gotchas found: (1) the mounted aura keeps the capability it was cast with: a mount summoned before skyriding resolved to ground cap 227, so
  TryFlyTo re-summons once if a fresh GetMountCapability is flying; (2) the old ground aura (458) survived Dismount+Cast, so it is removed with
  RemoveAurasDueToSpell and currentCap prefers the flying effect; (3) LaunchMoveSpline is applied a tick late (movespline Finalized() is true
  right after) - landing is only judged after 2 s; (4) a "too short" refusal must not be remembered (it blocked the real leg).
- Landing log from NoteArrival(), called from the AI tick (EnsureMountAbility) because MoveToArriving stops being called once in range.
- Config (slice copy configs/bots.d/bots.conf; the keys are not in worldserver.conf.dist, all Bot.* live in bots.conf here): Bot.Travel.Fly.Enable=1, Bot.Travel.Fly.MinDistance=150.

## Run (flyable zone: Badlands area 3 / Stranglethorn region, MountFlags 15)
Everard (guid 10, lvl 42, riding 375) on guide step 166 target (-7036,-2552).
`tools/observe/observe fly472 console '.bots teleport Everard -6400 -2700 300 0'` then `.bots position Everard` every 6 s:
  (-6398.8,-2700.3,380.1) (-6472.9,-2683.1,445.5) (-6558.1,-2663.3,456.3) (-6669.3,-2637.4,462.3) (-6787.0,-2610.1,462.3)
  (-6892.0,-2585.7,455.2) (-6973.2,-2566.8,436.2) (-7029.1,-2553.8,343.4); target ground z 252  => ~200 yd above ground mid-flight.
Bots.log: `Bot 'Everard' travelling by air: 653 yd, cruise z 442 (start z 300, target z 252), capability 494`
          `Bot 'Everard' landed at -7036,-2552,252 (0 yd from the target), ground z 252`
          `Bot 'Everard' learned skyriding (spell 376777 ...)` (first boots), `re-summoned mount spell 3363 (was 458)`.
Raw excerpt: stacks/evidence-archive-2026-10-13/docs/evidence/fly472/Bots-fly472.log (RAW-WINDOWS.md there).

## Ground-only area: NOT demonstrated live (open)
Queried AreaTable MountFlags: open-world areas without AllowFlyingMounts (13/ground|float|underwater): StranglethornVale 5339 (map 0, not reachable
at the classic coordinates: zone 33 is flags 15), Wintergrasp 4197 (map 571), Eversong/Ghostlands/Silvermoon 3430/3433/3487 (map 530),
Isle of Giants 6661 / Timeless Isle 6757 (map 870), the 2170 Mulgore variants 10397-10417 (map 1). The bot's guide step targets were all on
map 0, and cross-map hops do not go through MoveToArriving, so no ground-only same-map leg was staged inside the 50 min cap.
The refuse path itself ran live ("flight blocked/not allowed, ground mount: mount capability 227 here is not a flying one (area 3, mountflags 15)"
while the aura still carried the ground capability), and the code refuses when any sampled area lacks AllowFlyingMounts or the aura cap is not FLYING.
Left: stage a bot with a same-map step inside e.g. Wintergrasp (571) or Timeless Isle (870) and grep "flight blocked".
Also left: PickTravelMode/EstimateTravelTime still price a mounted leg at ground speed (air estimate not added).

## Ground-only case (follow-up run) - DEMONSTRATED
Bot: Havoctest (guid 20, blood elf, lvl 60). Area 3433 (Ghostlands, map 530), MountFlags 13 (no AllowFlyingMounts).
Staging: pool Max raised to 3 in the slice's configs/bots.d/bots.conf (Bot.AutoLogin.Max, the pool trims extra logins); logout two pool bots,
`.bots login Havoctest`, `.bots goal Havoctest questing`, `.bots teleport Havoctest 7260 -6850 100 530` (a same-map leg of ~300 yd to (7560,-6885), > MinDistance 150).
Fixes found on the way: (1) TryStartMount failed with SPELL_FAILED_MOVING (result 75) while the bot walked: now `StopMoving()` before the cast;
(2) the refusal reason now names the area: "no-fly area (mountflags lack AllowFlyingMounts): ...". Probe lines ("cap right after cast", "mounted aura") are TC_LOG_DEBUG.
Bots.log: `Bot 'Havoctest' flight blocked/not allowed, ground mount: no-fly area (mountflags lack AllowFlyingMounts): mount capability 227 here is not a flying one (area 3433, mountflags 13)`
`.bots position Havoctest` every 4 s: (7274.4,-6851.9,99.7) (7346.5,-6861.2,98.1) (7418.6,-6870.5,96.6) (7490.7,-6879.8,95.0)  => ~18 yd/s mounted ground (ground z, not cruise z).
Caveat: Havoctest has no 376777 row in character_spell and no "learned skyriding" line (HasSpell guard hit / not persisted); the refusal itself (cap 227 + area flags 13) is the proof of the gate.
Not re-run: the Badlands air leg on the new build (Everard not in the 3-bot pool this run).

## 376777 gap + final regression (run 3)
Cause (not a bug in the grant): 376777 is the spell of TraitDefinition 87379 (TraitNodeEntry 82376, node 64057) in the Skyriding
generic trait config (character_trait_config type 3, traitSystemId 1). Learning 376777 creates that config (its own effects); on every
later login Player::ApplyTraitEntry (Player.cpp:31220) re-learns it with `LearnSpell(id, dependent=true, ..., PlayerSpellTrait)`.
Player::AddSpell (Player.cpp:2797-2803) turns an already-known non-dependent spell into dependent with state CHANGED, and
Player::_SaveSpells (Player.cpp:22482-22486) DELETEs a CHANGED row and inserts only non-dependent spells. So the character_spell row
disappears after the second login while HasSpell stays true (hypothesis 2). The 472 guard (BotTravelMgr.cpp EnsureMountAbility,
`!HasSpell(376777)`) correctly skips; the bot knows skyriding at runtime through the trait. Every no-row bot has a generic config
(guids 9,10,12,13,20); every row bot is one that has not re-logged since its first grant. Raiford (21) lost its row the same way.
Not the warband mounts (CollectionMgr) and not spell_advanced_flying.cpp adv_flying_check (returns for bot sessions; item 448 C).
Probe (INFO, removed in the final commit): `Bot 'Havoctest' already knows skyriding (spell 376777): dependent true trait definition 87379 state 2`
(same for Morlune, Nolen).
Fresh bot: Bruce (guid 18, lvl 12, no row, no generic config): `.bots logout Nolen`, `.bots login Bruce` ->
`Bot 'Bruce' learned skyriding (spell 376777, known now true, spellinfo true)`; `saveall` -> character_spell `18 376777 1 0`, and a new
character_trait_config type 3 row (1791898926, entries 82373/82374/82376). Relogin + saveall -> row count 0, probe `dependent true trait
definition 87379 state 1`, and a SECOND generic config for Bruce (count 2).
Left (upstream-side, not fixed): each login adds one more generic Skyriding config (Everard has 12, 3 entry rows each) - Spell::
EffectCreateTraitTreeConfig (SpellEffects.cpp:6255) runs before the saved generic config is present in TraitConfigs. Separate item.

Fix in this run (TryFlyTo): regression run 1 on a4c30743bd showed `re-summoned mount spell 3363 (was 458), capability now 0` then a 30 s
refusal (`mount capability 0 here is not a flying one`) - the summon right after a teleport did not take, and the bot rode the first part
of the leg on the ground before flying a 277 yd air leg. Now: no mounted aura after the re-summon -> log "re-summon ... did not take
(cast result N)" and retry in 3 s instead of a 30 s remembered refusal. That branch was not hit on the final run (mount already flying).
Final regression (final build): `.bots teleport Morlune -6400 -2700 300 0` (Morlune lvl 39, same Badlands step 166 as Everard), positions every 6 s:
(-6399.0,-2700.2,380.9) (-6473.4,-2683.0,445.6) (-6559.0,-2663.1,456.4) (-6670.2,-2637.2,462.3) (-6787.8,-2609.9,462.2)
(-6892.6,-2585.6,455.1) (-6974.0,-2566.6,435.7) (-7029.2,-2553.8,342.7)
`Bot 'Morlune' travelling by air: 653 yd, cruise z 442 (start z 300, target z 252), capability 494`
`Bot 'Morlune' landed at -7036,-2552,252 (0 yd from the target), ground z 252`
Raw: stacks/evidence-archive-2026-10-13/docs/evidence/fly472/Bots-fly472-376777.log (md5 8c88edfe8de1d9bacc38ffcdc4ecc57f, RAW-WINDOWS.md row).
