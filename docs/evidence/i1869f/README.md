# Item 1869: stock per-unit costs on the map threads (slice i1869f)

Offline only (no server run measures these changes; the capacity run does). Source profile: the i1869d frame-pointer
profile, `$RUNTIME_ROOT/evidence/i1869d/perf-fp-breakdown/` (~1009 bots, 4 map threads, BotPerf off, 40509 samples).

## Profile reads (kids.py on script.txt)
- `Unit::_UpdateSpells` 18.80%: `Aura::UpdateOwner` 15.99%, own 1.76%, `SpellInfo::IsChanneled` 0.35%.
- `Aura::UpdateOwner` 16.04%: self 7.53%, `AuraEffect::Update` 5.07%, `Aura::UpdateTargetMap` 2.50%, `Aura::Update` 0.37%,
  `GetSpellModOwner` 0.18%, `ObjectAccessor::GetUnit` 0.16%, `FindCurrentSpellBySpellId` 0.07%.
- `AuraEffect::Update` 5.18%: self 3.84% (the early return of a non-periodic effect), `PeriodicTick` 1.27%.
- `Aura::UpdateTargetMap` 2.50%: `UnitAura::FillTargetMap` 1.74% (`Spell::SearchTargets` 0.88% for area auras,
  `ObjectAccessor::GetUnit` 0.48% for the static applications).
- `Creature::UpdateMovementCapabilities` 5.56%: `WorldObject::GetFloorZ` 4.25%, self 1.25%.

The aura cost is the count of auras times a per-aura update that does nothing: `Aura::Update` and the periodic tick
are 0.4% + 1.3%, the rest is walking every owned aura and touching its effects each map update.

## Aura census (offline)
`passive-census.py` (client data through dev-tools/wowdb2): per class and specialization, the passive spells with an
aura effect learned from the class skill lines (SkillLineAbility AcquireMethod 1/2, class from SkillRaceClassInfo) and
SpecializationSpells, split into static (no periodic aura type, no area effect), periodic and area. Output
`passive-census.txt`: 8-28 static per spec, 0-2 periodic, at most 1 area; talents, hero talents, racials, skyriding and
item auras come on top and are not counted here. The server-side count (`character_aura` holds only saved timed auras,
not passives) was not read: the slice was taken down before its census command answered.

Bot code applies no auras of its own: `rg AddAura src/server/game/Bots` finds only the `.bots aura` GM command;
the learned spells (`LearnSpell` in BotStageMgr, BotOmniumFolio, BotTravelMgr) are staging, runes and the skyriding
basics, and the self casts are mount, hearthstone, travel items and the hunter pet grant. The cost is stock per-aura
work, multiplied by the bot count and the 10 ms map update.

## Changes
1. `Aura::UpdateOwner` returns early when `Aura::IsIdleUpdate`: duration <= 0, no periodic effect (a mask kept by
   AuraEffect), no removed application to free, target map refresh not due. Equivalence: `Aura::Update` acts only when
   the duration is above 0; `AuraEffect::Update` returns at once for a non-periodic effect; the spell mod owner's
   taking spell is set and cleared with nothing in between (`Player::SetSpellModTakingSpell`); `_DeleteRemovedApplications`
   has nothing to delete; the refresh tick takes the full path, so the 500 ms target map cadence is unchanged.
2. `UnitAura::FillTargetMap`: the owner's own static application resolves to the owner without `ObjectAccessor::GetUnit`
   (the old code fell back to the owner when the lookup failed; when it succeeded it returned the owner).
3. `Unit::_UpdateSpells` expire loop: caster guid test before `SpellInfo::IsChanneled` (both pure).
4. `Creature::UpdateMovementCapabilities`: `GetFloorZ` only while MOVEMENTFLAG_FALLING is set; the height only decides
   clearing that flag. AzerothCore throttles the same function by the position at its last evaluation
   (`LastMovementFlagsPos`); the flag gate needs no position bookkeeping and changes no result.

Timers: `unit_aura_update` (one player's owned-aura loop; acted = an aura took the full update), `creature_move_caps`
(acted = floor height read). Tests: `tests/game/AuraIdleUpdate.cpp`, `tests/game/CreatureFloorHeight.cpp`.
