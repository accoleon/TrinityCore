# item672-ffcursor - start fast-forward drops the in-memory route cursor

Slice `slice-672`, binary `TrinityCore rev. b9a14db4232c` (the fix commit). Bot `Scdrak` (guid 45,
Alliance Dracthyr Evoker, race 52 class 13), created offline by `.bots create Scdrak 52 13` (never
logged in, so no fast-forward fired before staging), then `.bots logout Scdrak` (already offline).

Staging path: step 2 of the brief (offline cursor row), not the `.bots guide stage` fallback. No
`character_bot_goal` row, so the goal is the default `Questing` (5). Row read back after `.bots mode
Scdrak staged`, immediately before `.bots login Scdrak`:

    guid  guide_key                                                  step step_order goal giveups step_played_s step_attempts fail_step
    45    Leveling Guides\\Starter Guides\\Dracthyr Starter (10-15)  0    NULL       5    NULL    0             0             NULL

Bots.log after login (fixed build):

    INFO Bot 'Scdrak' start fast-forward: map 2570 (start 'Evoker') is not questable for bots; rewarded 30/30 quest(s), skipped 0 (level 10 -> 13, xp 5440), teleporting to X: -8196.3 Y: 745.3 Z: 78.4 O: 0
    INFO Bot 'Scdrak' MAP CHANGE 2570 (5829,-3064,251) -> 0 (-8196,745,78) options 0x0 spell 0 alive true transport none casting 0
    INFO Bot 'Scdrak' (level 13) selects guide 'Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Tiragarde Sound (10-70)' on map 1643 (945 steps): ...

Telemetry: one `Guide.selection.selected` (guide Tiragarde Sound), no `Guide.cursor.resumed` row.
After `saveall`: `character_bot_route` guid 45 = Tiragarde Sound step 2 goal 5; `characters.map` = 0.

`acceptance.check` (run with `tools/observe/observe slice-672 check --since-boot`): 8 passed, 0 failed.
