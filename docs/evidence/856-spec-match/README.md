# 856-spec-match - LFG seating prefers the bot whose current spec fills the role

Slice `slice-i856`, worldserver build `661b308a93ab`. Dungeon 12 (Stormwind Stockade, 1/1/3). Bots, read on the
slice before staging (`characters` + `ChrSpecialization.db2` Role):

| guid | name | level | primarySpecialization | Role |
|---|---|---|---|---|
| 25 | Scdhbjkyufj | 10 | 72 Fury | 2 damage |
| 26 | Scdabpetwqx | 10 | 71 Arms | 2 damage |
| 27 | Scdhbqwkrub | 10 | 73 Protection | 0 tank |
| 28 | Scdabzohqnj | 10 | 72 Fury | 2 damage |

Slice config (`configs/bots.d/bots.conf`): `Bot.AutoLogin.Min = 0`, `Bot.AutoLogin.Max = 0`, `Bot.Dungeon.Enabled = 1`,
`Bot.Dungeon.DungeonId = 12`, `Bot.Dungeon.QueueWithoutPlayer = 1` at the seating; `Bot.Questing.Enabled = 0` for
stagings A and B (below).

## Method (the shared rule)

`PreferSpecSeats` (BotLfgMgr.cpp): each picker first seats by its own rule (`TakePartySlot` in guid order;
`PlanFill`'s most-constrained-first `assign`), then applies only moves that keep each role's seat count exactly as
that rule seated it and strictly raise the spec-matched seats - a swap of two seated bots' roles, or a seated bot
replaced by an unseated one whose spec fills the seat. So the rule never seats fewer bots than today's.

## Runs (event store run ids, `telemetry slice-i856 runs`)

- **Run 2 - the brief's staging as written** (`.bots login` in guid order with the self-queue on): fail, from a
  seating race, not the rule. The first login triggers an immediate attempt (the 5 s timer is stale with no bot
  online), so 25 was seated alone: `Only 1/5 bots could be seated ...`, then `Bot 'Scdhbjkyufj' queued for dungeon
  12 as Tank`, `Bot 'Scdhbqwkrub' queued for dungeon 12 as Dps` - 2 `lfg_role` respecs (25 72->73, 27 73->72), the
  brief's baseline shape. Then the four bots' questing steps failed (Guide.step.failed, `step_relog`/`step_stopped`)
  and logged them out within 0-40 s of each login.
- **Run 4 - staging A**: questing off, self-queue off at boot, four logged in and online, then
  `Bot.Dungeon.QueueWithoutPlayer = 1` + `reload config`; 20 min soak. `full-pool.check`: 6/6 PASS
  (27 Tank, 25/26/28 Dps, specs 72,71,73,72). `spec_set` events for the four in run 4: none.
- **Run 5 - staging B (counterfactual)**: restart (clean finder state), only 25/26/28 online, same toggle.
  `counterfactual.check`: 5/5 PASS (25 Tank, 26/28 Dps). `spec_set` in run 5: exactly one,
  `{"from":72,"to":73,"to_name":"protection","why":"lfg_role"}` for Scdhbjkyufj.

Raw windows: `RAW-WINDOWS.md`.
