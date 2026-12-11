# Item 1686: `.bots logout` of a bot in its raid instance segfaults in Unit::RemoveFromWorld

Slice i1686, bots tip 613d8169ba; ASan build `BUILD_TYPE=RelWithDebInfo TRINITY_EXTRA_CMAKE_ARGS="-DASAN=1"`.
Config: Bot.Raid.Enabled = 1, Bot.Raid.DungeonId = "3316", Bot.Raid.PartiesPerWing = 1, Bot.Stage.SkipFinderItemLevel = 1.

## Cause

A Balance druid bot saved with an active Starfall (191034) aura logs in: `Player::LoadFromDB` -> `_LoadAuras`
reapplies it and `AuraEffect::HandleCreateAreaTrigger` creates its area trigger, which registers in the player's
`Unit::m_areaTrigger`. Health is set after the auras (Player.cpp `SetHealth(savedHealth)` after `_LoadAuras`), and the
bot is killed during the load by its own Power of Goldrinn (394046, `Combat.damage` row with `killed`, before
`Pool.login.attached`). The death removes Starfall; the area trigger's `RemoveFromWorld` looks its caster up with
`ObjectAccessor::GetUnit`, which returns nothing for a player not yet in the world (`AddPlayerToMap` runs later in
`HandlePlayerLogin`), so `_UnregisterAreaTrigger` is skipped and the freed trigger stays in `m_areaTrigger`
(`Map::RemoveAllObjectsInRemoveList` deletes it). The bot's next `RemoveFromWorld` - the stage file's
`.bots logout` - reads it in `Unit::RemoveAllAreaTriggers` (`at->GetTemplate()`, inlined into
`Unit::RemoveFromWorld`): `backtrace-repro-asan.txt`. Run 40's crash had the same shape: Wgdruidgc (Balance) died to
394046 during its post-restart login and crashed on its logout.

## Fix (957da1260d)

`AreaTrigger` keeps the unit it registered with (`_registeredCaster`) and unregisters from it in `RemoveFromWorld`;
`Unit::RemoveAllAreaTriggers` unbinds every trigger it takes off its list.

## Trials

| roster | binary | sequence | result |
|---|---|---|---|
| gc | Release 613d8169ba | Twin Fangs pull, 2 dead unreleased, `logout-gc.stage` | no crash |
| gch | ASan 613d8169ba | deploy restart with the roster in the raid (all alive), `logout-gch.stage` at login | no crash, no report |
| gci | ASan 613d8169ba | Nek'zali pull, 10 dead, restart, logout 8 s after login (3 died at login, all rezzed before the logout) | no crash, no report |
| gcj | ASan 613d8169ba | (the vehicle use-after-free restarted the server), logout 4 min after login | no crash, no report |
| gck | ASan 613d8169ba | trash in the raid, restart, `logout-gck.stage` at login | heap-use-after-free at `.bots logout Sarsamgck` |
| gck | ASan 957da1260d (fix), boot 1 | `relog-gck.stage`: Sarsamgck (Starfall saved, 161 ms) logs in, dies to 394046 during the load, logged out with the roster | no crash, no report |
| gcl | ASan 957da1260d (fix), boot 2 | trash in the raid, restart, `logout-gcl.stage` at login: Hrdruidgcl, Wgdruidgcl (394046) and Maddoxgcl died at login, dead and unreleased at their logout | no crash, no report |

`after-logout.check` / `.out`: rosters offline, groups and instance locks after the logouts.
