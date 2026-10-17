# Item 656 - Entropic Rift SIGSEGV

## Fix
`spell_priest.cpp` `spell_pri_entropic_rift_periodic::HandlePeriodic`: copies `at->GetInsideUnits()` into `insideBefore` and iterates the copy; after the loop, if the live set differs, logs
`TC_LOG_DEBUG("spells.priest", "Entropic Rift: inside units changed during tick (before {}, after {}) caster {}", ...)`.
Build OK, slice worldserver runs the new binary (rev 446797f base + working change), RestartCount 0, no segfault.

## Staged run: INCONCLUSIVE (acceptance line NOT produced)
Round 1 of 3 (see staging.txt): level-80 shadow priest bot Riftpriest, 5 Young Wolf (299, ~4.3k hp, not 1 hp), shadow rotation + leveling goal.
- Void Torrent 263165 cast 4x on 'Mangy Wolf' (Bots.log "rotation cast verified"), but the bot (ungeared) died to the wolves, no wolf was killed, 0 'changed during tick' lines, 0 crashes.
- Targets staged 5, killed by 447448: 0 (not confirmed), 'changed' lines: 0.
- No hostile pet/summon staged: a hostile *player* pet (RemovePet path) needs a PvP-flagged warlock/hunter bot; not achieved in budget. Creature deaths do not synchronously ExitAllAreaTriggers, so the likely mutation event remains pet death (Player::RemovePet) / unsummon / logout - UNPROVEN here.
- health exit 1 only from an un-allowlisted ERROR "SendPerksProgramActivityUpdate" (bot login), unrelated; restarts 0, segfaults 0.
- Gotchas: Bot.AutoLogin pool logs out manually logged-in bots (set pool 0/0 + Bot.Test.CharacterName); `.bots create <name> <raceId> <classId> <gender>` takes numbers; `observe logs --match count` takes `--grep RE`.

## Audit of 7 sibling loops
| site | verdict |
|---|---|
| spell_hunter.cpp:278 | safe: body only casts a visual spell at a position on a unit; no kill/teleport/unsummon (note: unchecked GetUnit null deref, pre-existing) |
| spell_shaman.cpp:3459 | safe: CastSpeedBuff applies an assist aura; cannot remove units from the AT |
| arena_empyrean_domain.cpp:159 | safe: players only, MovePlayerDown (no exit-world) |
| battleground_temple_of_kotmogu.cpp:604 | safe: players only, CastSpell credit on self |
| boss_guarm.cpp:552 | safe: players only; a player death does not RemoveFromWorld/ExitAllAreaTriggers |
| boss_telash_greywing.cpp:275,299 | safe: no cast in 275 loop (early return); 299 casts on caster outside set mutation |
| boss_tidesage_council.cpp:425 | safe: dispel-ward self casts on boss/player; no unit removal |
None changed.

## Left
Stage a PvP-hostile warlock/hunter bot pet (or a creature with a TempSummon killed by 447448) and 1-hp targets to get >=1 'changed during tick' line.
