# Item 656 - Entropic Rift SIGSEGV

## Fix
`spell_priest.cpp` `spell_pri_entropic_rift_periodic::HandlePeriodic` iterates a copy of `at->GetInsideUnits()`.
Mechanism: a rift damage cast (447448) in the loop can kill the caster -> aura 450193 is removed -> `spell_pri_entropic_rift_aura::HandleRemove` calls `at->Remove()` -> `Map::AddObjectToRemoveList` -> `WorldObject::CleanupsBeforeDelete` -> `AreaTrigger::RemoveFromWorld` runs synchronously and empties the inside set. The object is freed later in `Map::RemoveAllObjectsInRemoveList`, so `at` stays a valid pointer for the rest of the tick. It is not a pet's `RemovePet` path.
The loop now breaks once `!at->IsInWorld()` (tested at the top of each iteration). The item-656 debug line ("inside units changed during tick") is removed.
Build OK, slice worldserver runs the new binary, RestartCount 0, no segfault.

## Staged run: INCONCLUSIVE (acceptance line NOT produced)
Round 1 of 3 (see staging.txt): level-80 shadow priest bot Riftpriest, 5 Young Wolf (299, ~4.3k hp, not 1 hp), shadow rotation + leveling goal.
- Void Torrent 263165 cast 4x on 'Mangy Wolf' (Bots.log "rotation cast verified"), but the bot (ungeared) died to the wolves, no wolf was killed, 0 'changed during tick' lines, 0 crashes.
- Targets staged 5, killed by 447448: 0 (not confirmed), 'changed' lines: 0.
- No hostile pet/summon staged: a hostile *player* pet (RemovePet path) needs a PvP-flagged warlock/hunter bot; not achieved in budget. Creature deaths do not synchronously ExitAllAreaTriggers, so the likely mutation event remains pet death (Player::RemovePet) / unsummon / logout - UNPROVEN here.
- health exit 1 only from an un-allowlisted ERROR "SendPerksProgramActivityUpdate" (bot login), unrelated; restarts 0, segfaults 0.
- Gotchas: Bot.AutoLogin pool logs out manually logged-in bots (set pool 0/0 + Bot.Test.CharacterName); `.bots create <name> <raceId> <classId> <gender>` takes numbers; `observe logs --match count` takes `--grep RE`.

## Re-audit of sibling GetInsideUnits loops
Criterion: can the loop body remove the area trigger itself (caster death, aura removal, `at->Remove()`) or remove a unit from the world mid-iteration?
| site | verdict |
|---|---|
| spell_hunter.cpp:268 Binding Shot | safe: body casts visual 117614 at a position; null guard on GetUnit added (changed) |
| spell_shaman.cpp:3442 Wind Rush Totem | safe: assist speed aura on friendly units; nothing dies or leaves the world |
| spell_warlock.cpp:1018 Rain of Fire | safe: copies every trigger's inside set into its own set first, then uses only GetTarget() |
| arena_empyrean_domain.cpp:159 | safe: players only; MovePlayerDown casts a cosmetic and a spline move, no teleport |
| battleground_temple_of_kotmogu.cpp:605 | safe: players only; self-cast achievement credit |
| boss_guarm.cpp:552 (OnRemove) | safe: runs inside RemoveFromWorld before the set is cleared; damage on a player cannot remove a player from the world; trigger already removing |
| boss_telash_greywing.cpp:275,299 | safe: 275 has no cast in the loop; 299 casts on the caster then breaks |
| boss_tidesage_council.cpp:425 | safe: self-cast 272001/272002 (dispel + remove auras 267818/267899/209858 + script effect); 267905 is a spell-effect trigger (effect 179), not owned by an aura those remove |

## Left
Stage a PvP-hostile warlock/hunter bot pet (or a creature with a TempSummon killed by 447448) and 1-hp targets to get >=1 'changed during tick' line.
