# i1869e - bot hot paths cut without a behaviour change (item 1869)

Offline only: no server run, no measurement. The input is the i1869d frame-pointer profile (~1009 online bots, 4 map
threads, BotPerf off): `$RUNTIME_ROOT/evidence/i1869d/perf-fp-breakdown/script.txt.zst`, 40509 samples.
`an.py kids|parents <frame>...` (run beside the decompressed `script.txt`) prints the direct callees or callers of a
frame as a share of all samples; `profile-targets.txt` is its output for the frames below. Shares are of all samples.

## Changes

| # | path | profile share targeted | cause | fix | equivalence |
|---|---|---|---|---|---|
| 1 | `BotDungeonMgr::PartyGathered` (BotDungeonMgrHold.cpp) | PartyGathered 1.78% (EyesMeet 1.11, UnitsEyesMeet 0.45, of which the tank's own EyeZ 0.46); callers LogPartyCohesion 1.26, GatherHold 0.52 | `UnitsEyesMeet(bot, member)` re-measured the tank's eye (a height query plus an upward ray and a bisection) for every member; LogPartyCohesion and GatherHold ask the same sight question of the same pairs in the tank's tick | the tank's eye is measured once per world tick and position; each member's two-way eye test is memoized on `Run::Gather.SightMemo` for the world tick (`GameTime::GetGameTimeMS`), keyed by the tank's and the member's exact x/y/z and collision height | `UnitsEyesMeet(v, u)` is by definition `EyesMeet(v->GetMap(), v->GetPhaseShift(), vx, vy, EyeZ(..., vx, vy, vz, vh), u)`; the memo is used only for bitwise-equal inputs in the same world tick, so every answer is the one the call would compute. The `Group.lead.sight` row's own core line-of-sight and EyeZ reads are unchanged. Not covered: a gameobject's collision toggling between the two asks inside one map update (a door opening mid-tick), which the bot update order can already place on either side |
| 2 | `BotHazard::GetCreatureHazardRadius` (BotHazardMgr.cpp) | 0.71% (IsHostileTo 0.39, Aura::GetCaster 0.19) | every aura on every creature in the shared hazard scan had its caster looked up and asked IsHostileTo before the spell's effects were read | an aura whose spell has no PERIODIC_TRIGGER_SPELL(_WITH_VALUE) effect is skipped first | the original loop over effects `continue`s every effect of such an aura, so it can never return true for it; the caster test is pure (ObjectAccessor lookup, reaction), so its order against the effect test changes nothing. Same first matching aura, same radius and ids |
| 3 | `BotDungeonMgr::UpdateTankless` (BotDungeonMgr.cpp) | 0.58% (StringVFormat 0.23, GetRole 0.11, GetSpecName 0.02) | the roster text (`name (spec, role N)`) and the present list were built every tick for each member before the tank was found | the first loop only looks for a tank; the present list and the roster are built after the 60 s bound has passed | when a tank exists both versions return false with TanklessSinceMs = 0; when none exists the first loop of the original visited every member, and the new second loop visits the same members in the same order with the same reads, so `present`, `roster` and the `run.end` text are identical; the bound/present checks are the same conditions in the same order (`present.empty()` only ever mattered after the bound) |
| 4 | `BotRotationMgr::TrackOutOfMelee` (BotRotationMgr.cpp) | TrackOutOfMelee 0.47%, IsPartyTank inside it 0.45% | `IsPartyTank(bot)` (LFGMgr::GetRoles + Group::GetLfgRoles + _assignment finds) ran for every bot every rotation tick, the questers included | return first when the bot has no victim or is out of combat and has no book open | in that state the original returned with no effect on both paths (not the tank: return; the tank with no book: return). `StateFor` is the existing state accessor |
| 5 | `BotRotationMgr::KickSpellOf` / `ReadyKickSpell` (BotRotationMgr.cpp, BotRotationDsl.h) | ExprReferencesGate 0.54% self, 0.34% of it under KickSpellOf | every call re-walked every rule's target and guard expression trees (`RuleIsInterruptAction`) to find the kick rules | `BotRotationDsl::Parse` records `Program::InterruptRules()` (indices, text order); the two lookups walk only those | a program is immutable after Parse; the list is exactly `{ i : RuleIsInterruptAction(Rules()[i]) }` in order, so the loops see the same rules in the same order. Catch2: `InterruptRules lists the interrupt rules in text order` and the per-file check in `Every rotation file parses with the engine parser` (34 strategy rows with an interrupt rule, 0 mismatches) |
| 6 | `BotRotationMgr::StrategyRangedPosture` / `KeepsMeleeInBossEncounter` (BotRotationMgr.cpp) | StrategyRangedPosture 0.69% (SelectRotationSpec 0.07, unresolved 0.56) | `GetRotationSpec(bot)` (SelectRotationSpec: map lookups and the stored-rotation shared lock) was called twice per call | one call, its value used for both | same function, same inputs, no write between |
| 7 | `BotDungeonMgr::IsDrivingRun` (BotDungeonMgr.cpp) | 0.49% self | `LFGMgr::GetState` (a PlayersStore find) asked up to three times | read once | IsRefillState and the checks between write no LFG state |

Estimated together: about 2.4-2.7% of all samples (about 8% of the bot-framework share of 31.6%); the capacity run
measures it.

## Timers (BotPerf)

New: `hazard_scan` (BotHazard::ScanWorld, the scan change 2 lives in), `dungeon_party_gathered` (change 1; acted = a
member's sight came from the memo), `rotation_kick_spell` (change 5). Existing: `dungeon_cross` (change 3),
`rotation_out_of_melee` (change 4). Changes 6 and 7 have none: they are sub-microsecond lookups entered many times per
bot tick, where a Scope (two clock reads and four shared atomics while on) would cost more than the lookup it times;
their callers' timers (`ai_instance_party`, `rotation_*`) carry them.

## Not changed, recorded

- `BotLfgMgr::GetRole` (1.16%, LFGMgr::GetRoles 0.54 + Group::GetLfgRoles 0.55, both lookup self time): a per-tick memo
  would answer stale inside a tick in which the bot's own update joins or leaves the finder; not behaviour-neutral as
  written. Change 4 removes its largest caller's out-of-combat share.
- `BotRotationMgr::ResolveRotationCached` keys on `_resolveGeneration`, but `SetBotRotationByName` (`_storedRotation[entry->Guid] =
  specId`, BotRotationMgr.cpp) does not bump it: a GM `.bots rotation` pin is not seen by the cached path until another
  bump. So StrategyRangedPosture was not moved onto that cache.
- `LFGMgr::GetDungeon` / `GetDungeonMapId` use `GroupsStore[guid]` (operator[]: insert) and are reached from map threads
  through `inLfgDungeonMap` (IsDrivingRun): a concurrent insert into a std::map from map worker threads.
