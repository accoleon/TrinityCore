# Raid Finder button: client readings (Andra, level 90 paladin, guid 4, slice i1385ab)

`tools/observe/observe i1385ab wth eval Andra '<lua>'` replies, verbatim.

## Before: binary 13454522a2 (no SMSG_PAST_TIME_EVENTS)

```
req=2 {"results":[{"en":true,"lfd":true,"lfr":false,"lv":90,"n":131,"why":"This feature is not yet available."}]}
req=3 {"results":[{"j":false,"rd":[false,1366400,0,82150,0,0,0],"rw":[true,0,0,0,0,0,0]}]}
req=5 {"results":[{"e":false,"t":"Raid Finder"}]}
```
(`lfr`/`why` = `C_LFGInfo.CanPlayerUseLFR()`, `en` = `IsLFREnabled()`, `lfd` = `CanPlayerUseLFD()`, `n` = `GetNumRFDungeons()`,
`rw`/`rd` = `GetLFGDungeonRewards(3155/2746)`, `j` = `IsLFGDungeonJoinable(3155)`, `e` = `GroupFinderFrame.groupButton2:IsEnabled()`.)

## Probes that did not change `CanPlayerUseLFR()` (each still `false, "This feature is not yet available."`)

- raid finder wings in `SMSG_LFG_PLAYER_INFO`'s Dungeon list (commit 9dcc74d51b): 76 entries sent, wings 3155, 3156, 3159, 3160, 3126, 3316-3319 among them;
- the same with the item level lock removed (probe only, never committed): 3155 unlocked, `IsLFGDungeonJoinable(3155)` true;
- `FeatureSystemStatus.LfdEnabled = true` (probe only, never committed);
- world states 30220, 21523, 32227, 32228 set to 1 with `.debug worldstate` (the world-state terms of the wings' RequiredPlayerConditionId expressions), then a relog.

## After: binary b483916d33 (SMSG_PAST_TIME_EVENTS at login), `run-test lfr-button.test` exit 0

```
INFO WTH reply req=2 player=Andra ok=1 json={"results":[{"a":true,"b":""}]}
DEBUGCMSG_DF_JOIN [Player: Andra Player-1-00000004, Account: 1] roles: 8, Dungeons: 1
DEBUGPlayer-1-00000004 joined (player), Members: Andra. Dungeons (1): 2824
INFO WTH reply req=7 player=Andra ok=1 json={"results":[{"m":"queued","ok":true}]}
DEBUGCMSG_DF_JOIN [Player: Andra Player-1-00000004, Account: 1] roles: 8, Dungeons: 1
DEBUGPlayer-1-00000004 joined (player), Members: Andra. Dungeons (1): 2746
INFO WTH reply req=11 player=Andra ok=1 json={"results":[{"m":"queued","ok":true}]}
S->C [SMSG_PAST_TIME_EVENTS 0x450066 (4522086)] size=136 account=1 char=Andra
```
The same result without the wing list (ablation build): `{"results":[{"b2":true,"lfr":true,"rw":[true,0,0,0,0,0,0],"why":""}]}`.

The Venomous Abyss wings in the raid finder list: 4 (`lfr-button.test` req=5). They are locked for Andra by item level
(lock reason 4: average 208.7 against MinGear 273), so the queue test uses the joinable wing 2824 (Seat of the Pantheon).
