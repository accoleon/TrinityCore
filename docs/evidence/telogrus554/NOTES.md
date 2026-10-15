# Item 554 - Telogrus follower leash + mount (130919), slice alleria554

Commits (branch slice/alleria554 off bots 8c704c3c97):
1. `Core/Entities: honour SummonPropertiesFlags::DespawnOnSummonerLogout` (Object.cpp SummonCreature registers flagged player summons in Player::_privateSummons, TempSummon::RemoveFromWorld unregisters; NYI comment removed in DBCEnums.h)
2. `Core/Entities: keep linked summons with their summoner` (TemporarySummon.cpp/.h, Player.cpp/.h, MovementHandler.cpp)
3. `DB/Creature: mount Alleria (130919) with her summoner` - sql/updates/world/master/2026_10_15_05_world_telogrus_follower_mount_aura.sql (creature_template_addon.auras='147066' for 130919)

## Design
- Predicate `TempSummon::IsLinkedSummon()`: summoner is a Player that has a SPELL_AURA_LINKED_SUMMON aura whose TriggerSpell == the summon's CreatedBySpell (cached per summon). Everything below applies only to such summons.
- `TempSummon::UpdateLinkedSummon` (0.5 s tick, from TempSummon::Update; the summon is made an active object so it keeps updating even when far away):
  - speed: while summoner IsMounted()||IsFlying(), SetSpeedRate(WALK/RUN/FLIGHT) = summoner's rate; restored (UpdateSpeed + template speed_walk/speed_run) on dismount.
  - flight: summoner->IsFlying() -> SetCanFly + SetDisableGravity; on landing wait until the summoner is within 1.5 yd of her floor, then relocate her to the ground beside her (MotionMaster::MoveFall did nothing visible, and relocating on the first not-flying tick put her at flight height).
  - leash: > 50 yd (3D) for 3 s -> `LeashToSummoner` = StopMoving + NearTeleportTo beside the summoner (same creature, GUID/AI/quest state kept). Fires in combat.
  - re-adds creature_template_addon auras when not in combat: CreatureAI::_EnterEvadeMode -> RemoveAurasOnEvade drops 147066 after a fight otherwise.
- Teleport trigger: `WorldSession::HandleMoveTeleportAck` -> `Player::LeashLinkedSummons()` over m_Controlled -> `TempSummon::RequestLeash()` (flag only; the summon relocates itself in its own Update).
- WHY the relocation runs in the summon's own Update: calling NearTeleportTo from the Player/session thread while she is moving is silently cancelled - Creature movement later in the same Map::Update calls Map::CreatureRelocation (same cell) which RemoveCreatureFromMoveList()s the pending cross-cell move. First tries (player-driven) left her walking along her old path.
- Mount display itself is upstream 147066 (spell_gen_mount_check_aura, spell_generic.cpp:4930): only when the summoner is mounted and (not in combat or flying) -> expected that she is not mounted while Andra is in combat.

## Acceptance (client, Andra guid 4 on 48962, `.gm off` for A/C/D/F/G; B/E with `.gm on` because Tranquillien/spire adds put Andra in combat)
Slice-only debug logger Logger.entities.unit.linked=2 (per-tick log removed from the committed code; the pass/fail below was read from it). PNGs: archive, see RAW-WINDOWS.md.
- A PASS: `.go xyz` 700+ yd same map (spire top 7843.76 -7918.11 308.5) -> 1-3 s later `pos 7844,-7913 dist 4.8 z 308.2/308.2`; A-teleport-alleria-beside-andra.png. (She does not need to path: the spire top is not reachable from below.)
- B PASS: mounted `.aura 458`, ride ~145 yd (7564 -> 7709): `dist 4.7..13.5` (< 15), `mountDisplay 81648`, `runSpeed 14.00/14.00`; B-ground-ride-mounted-81648.png, B-mounted-beside-andra.png (Alleria on a gryphon next to Andra).
- C PASS: `.gm fly on` + flying mount 32243: `summonerFlying true ... canFly true mountDisplay 81648 runSpeed 14.00/14.00`, `dist 4.8` while descending ~4.6 yd/s over 15 s; landing (`.gm fly off`): `z 308.2/308.2 dist 4.8 canFly false`; C-flying-together.png. NOTE: flying out of area 3433 (into Eversong) removes aura 258930 so she despawns (spell_area, expected).
- D PASS: `.unaura 458` -> `mountDisplay 0 runSpeed 8.00/7.50` (back to template 8.00).
- E PASS: `.modify speed all 3.5` outrun on foot: dist 54.0 .. 58.1 -> `TempSummon::UpdateLinkedSummon: Creature-0-1-530-0-130919-00000000A3 is too far from Player-1-00000004, relocating` -> next tick `pos 7678,-6861 dist 5.9`.
- F PASS: relog -> one summon per login (old guid A3 stops ticking, new 4C3 starts; 160 vs 95 ticks, no overlap), logout despawns it (flag path); F-relog-one-alleria.png.
- G PASS: real right-click on rift 130877 -> 'Telogrus Rift / New Stage / Speak with Umbric.' + 'Alleria Windrunner says: There, up ahead.'; G-rift-click-telogrus-rift-stage-1.png.
- Log errors: none from these paths; the ERROR lines in Server.log are startup spell-script validations and `SendPerksProgramActivityUpdate` (pre-existing).

## Open / not done
- Mount not shown while the summoner is in combat (upstream 147066 condition); she is also unmounted for the other reason above (evade strip, now re-added out of combat).
- Andra dying (fall) despawns Alleria (DespawnOnSummonerDeath) and she is not re-summoned until relog/area re-entry - pre-existing, not part of 554.
- Death/cross-area: spell_area owns it.
- Client drive tips: Escape on a fresh login closes the 'What's New' popup; mouse buttons left+right held = run forward, `key Num_Lock` autorun did not move; after `.gm fly off` press space once so the server sees the movement flag change.
