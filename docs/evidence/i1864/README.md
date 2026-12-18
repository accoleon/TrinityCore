# i1864 - `.bots lfg join|leave`: queue the client's character for one finder dungeon from the console

## Command

    .bots lfg join <character> <dungeonId> [tank|healer|damage]
    .bots lfg leave <character>

`<character>` is an online player character (the client's own, a self-bot's); a bot the framework drives is
refused (`'X' is a bot: ...`). `<dungeonId>` is an LFGDungeons id the finder loaded (a dungeon, a random entry, a
raid finder wing). Without a role the active specialization's role is used. RBAC 1038 `Command: bots lfg`.

## Code path

`HandleBotsLfgJoinCommand` (BotCommands.cpp) -> role check against the class's specializations -> the client
handler's leader rule (`WorldSession::HandleLfgJoinOpcode`) -> `LFGMgr::JoinLfg(player, roles | LEADER, {id},
&result)`. `JoinLfg` runs the same checks as the client's Find Group (RBAC join permission, battleground,
deserter 71041, random cooldown 71328, Freeze 9454, group size, dungeon types, `GetCompatibleDungeons` ->
`GetLockedDungeons`: expansion, map disables, instance lock, MapDifficulty conditions, the row's
PlayerCondition, the Chromie Time era mask, content-tuning level, item level, access requirements) and sends the
client `SMSG_LFG_UPDATE_STATUS` (JOIN_QUEUE_INITIAL, ADDED_TO_QUEUE) and `SMSG_LFG_JOIN_RESULT`. Its new optional
`LfgJoinResultData* result` receives what was sent, and the command prints it: `GetJoinResultName`,
`GetLockStatusName` (LFGMgr.cpp).

## Results (console replies, this slice)

    .bots lfg join Amelia 12          -> LFG join ok: 'Amelia' queued for 12 'Stormwind Stockade' as Tank, Leader (queued alone).
    .bots lfg join Andra 3316 tank    -> LFG join refused: ... LFG_JOIN_NO_SLOTS (34).
                                           Andra: 3316 locked by LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE (4), required item level 273, current 208.7.
    (.bots gear Andra provision tank raid -> avg ilvl 292.0)
    .bots lfg join Andra 3316         -> LFG join ok: 'Andra' queued for 3316 'The Soulcoilers' as Tank, Leader (queued alone).
    (.aura 71041 typed in the client)
    .bots lfg join Andra 3316         -> LFG join refused: ... LFG_JOIN_DESERTER_PLAYER (40).
    .bots lfg join Andra 12 tank      -> (after .unaura) LFG_JOIN_NO_SLOTS (34); Andra: 12 locked by LFG_LOCKSTATUS_TOO_HIGH_LEVEL (3)
    .bots lfg leave Andra             -> LFG leave: 'Andra' left the finder (was Queued).

The Stockade: the wait fill queued Korban (healer), Keelor, Kevyn, Zenet (damage); proposal 2 was sent to all
five and accepted by each, Amelia (self-bot, guid 2) with `by=bot` (telemetry `Group/finder/proposal`); the
party entered map 34 (instance 2) and Amelia pulled as the tank (`bots dungeon status`: 13 pulls, 49 kills, 0
deaths at step 6 when the client switched characters).

`lfg-join.check` is the acceptance table (`observe i1864 check`).
