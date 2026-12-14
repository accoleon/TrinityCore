# item 1810: SIGSEGV in Unit::UpdatePetCombatState at grid unload

Cause (code path): Player::LoadFromDB loads traits (Spectral Illusion 1250378, a proc aura with ProcTypeMask
DEAL_HELPFUL_SPELL, ProcChance 101, no spell class mask) and then _LoadInventory -> Player::ApplyEquipSpell casts
the item equip spells on the player before Map::AddPlayerToMap. The self-cast Stabilizing Gemstone Bandolier
1251905 procs 1250378 -> 1250385 (SummonProperties 6484, Title 7 -> UNIT_MASK_MINION). Map::SummonCreature
created the Minion with m_owner = the loading player; Unit::SetMinion refused the link ("owner not in world"),
so the minion entered the map with an empty owner guid and outside m_Controlled. Player::RemoveAllControlled at
logout never sees it, the player is freed, and at Map::UnloadGrid Minion::RemoveFromWorld calls
SetMinion(false) through the freed m_owner. Uprooted Lasher 254697 (trinket Sapling of the Dawnroot 1250604 ->
1263077) takes the same route.

Fix: Map::SummonCreature returns nullptr for an owned summon (guardian, puppet, totem, minion) whose summoner
unit is not in the world; Minion::RemoveFromWorld calls SetMinion(false) only when the owner guid is set.

- `before-after-lines.txt`: the before lines and the proc chain read from the diagnostic build; the after drops.
- `after.check` / `after-check.txt`: acceptance over the fix boot (`observe i1810 check --since-boot`).
- `encounter-{2..6}-ref.{txt,json}`: the five concurrent raid finder Nek'zali kills (`telemetry encounter N --ref`).
- `RAW-WINDOWS.md`.

Before (bots tip, two boots): 1 "owner not in world" + 1 "is not the minion of owner 0" each.
After (77fe1375e3): 0 and 0 over 112 rejoins (6 summons dropped), 2225 illusions linked in the world and 2204
unlinked, 5/5 kills, 0 deaths, worldserver up through the run.
