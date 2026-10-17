# Item 625 - "CastSpell: unknown spell 0" (player) and "unknown spell 89572" (GO 207063)

## 1. Spell 0: the caller
`Unit::UpdateMountCapability()` (src/server/game/Entities/Unit/Unit.cpp ~8516) re-casts the mount
capability's speed aura: `if (!HasAura(capability->ModSpellAuraID)) CastSpell(this, capability->ModSpellAuraID, aurEff);`.
11 MountCapability rows have **ModSpellAuraID = 0** in 12.1 DB2 (wowdb2 `find MountCapability --where ModSpellAuraID=0`):
202 203 315 336 483 484 509 511 512 562 (+1). `HasAura(0)` is false, so a unit mounted on one of them
casts spell 0 on every login (CharacterHandler.cpp:1874) and every area update (Player::UpdateArea).
Mount types reaching them: 204 (Kessel's Elekk 31973), 264 (Darkmoon Pony 104515, Khaz Modan Ram 104517,
Darkmoon Strider 134931, Perplexed Pony 164601), and Mount.db2 types 409/435/442 (spells 430833, 430747, 441313).
Live Kelvar is a dwarf (Khaz Modan Ram is a type-264 mount); the stress573b bursts are login/teleport
area updates of bots saved mounted.

The same pattern sits in `AuraEffect::HandleMount` (src/server/game/Spells/Auras/SpellAuraEffects.cpp ~2846,
`target->CastSpell(target, mountCapability->ModSpellAuraID, this)`), which already guards the removal
(`ModSpellAuraID > 0`, line ~2868) but not the cast; it is guarded too.

Backtraces (instrumented binary: temporary `backtrace()`+`dladdr` offsets in WorldObject::CastSpell,
resolved with `addr2line -C -f` against the slice's worldserver; instrumentation reverted, Object.cpp unchanged):
```
ERRORCastSpell: unknown spell 0 by caster Player-1-00000004
ERRORI625TMP bt: 0x17d0dae 0x1948d87 0x184c84b 0x185dfff 0x18ceabe 0x1a85f00 0x1a8fe53 ...
  WorldObject::CastSpell <- Unit::UpdateMountCapability <- Player::UpdateArea <- Player::UpdateZone
  <- Player::SendInitialPacketsAfterAddToMap <- WorldSession::HandlePlayerLogin <- HandleBotPlayerLogin lambda
ERRORCastSpell: unknown spell 0 by caster Player-1-00000004
ERRORI625TMP bt: 0x17d0dae 0x1948d87 0x1a86f81 0x1a8fe53 ...
  WorldObject::CastSpell <- Unit::UpdateMountCapability <- WorldSession::HandlePlayerLogin (CharacterHandler.cpp:1874)
```
One distinct caller (Unit::UpdateMountCapability), two call paths; plus the sibling HandleMount site.

## Repro (staged, minutes)
An organic 150-bot login wave (Bot.AutoLogin.Min/Max=150) + an all-bot LFG queue
(Bot.Dungeon.QueueWithoutPlayer=1, DungeonId "2362,2361,1193,1206", PartiesPerDungeon=3, 55 bots in
dungeons) over ~20 min produced **0** hits: the slice's template bots are not saved on a zero-capability
mount. Staged instead: copy a self-cast aura row of offline bot Andra (guid 4) into spell 31973
effectMask 1 + character_aura_effect amount 202, then `.bots login Andra`.
- unfixed (instrumented) binary: **2** `unknown spell 0 by caster Player-1-00000004` lines on that login.
- fixed binary: same staging (aura still on Andra after saveall), **0** lines; whole boot incl. the 150-bot wave: 0.

## 2. GO 207063 trap spell 89572
sql/updates/world/master/2026_10_17_04_world_shaft_of_sunlight_trap_spell.sql:
`UPDATE gameobject_template SET Data3=0 WHERE entry=207063 AND Data3=89572;` (user: "Clear the spell").
Applied by the updater on the fixed boot (updates row present); Kelvar teleported to (6282.77,-1123.01) map 1
next to spawn 225934: 0 `unknown spell 89572` lines.

## Acceptance
`tools/observe/observe slice-i625 check docs/evidence/i625/accept.check` -> 6 passed, 0 failed.
`wow-sql-migration check` verdict ok. `git diff 4da7e94d18..HEAD -- src/server/game/Entities/Object/Object.cpp` empty.

## Left
Nothing for the item. The slice's bots.conf was raised to 150 bots + the LFG harness for the repro attempt
(slice config only, not the tree).
