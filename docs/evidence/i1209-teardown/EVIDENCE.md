# i1209-teardown: one per-bot teardown list walked by BotMgr::LogoutBot

Build: slice/i1209 @ bf34500204 (worldserver banner `TrinityCore rev. bf345002043d`), run 3 of the slice's event log.

## Inventory
`inventory.tsv`: every ObjectGuid-keyed map/set member of `src/server/game/Bots/*.h` (125), with its
`// bot-state:` tag: 59 teardown, 18 lock, 10 kept, 38 owner.

## Staged run (Vpdkrunf, map 609, goal none)
1. `.bots moveto Vpdkrunf 2340 -5700 110 300 walk` -> `Travel.moveto.start` at 18:05:37.192 PST.
2. `.bots logout Vpdkrunf` at 18:05:42 -> one `Pool.teardown.<manager>` event per BOT_TEARDOWN entry (17),
   every one `left=0`; `Pool.teardown.Quest before=3`; `Travel.moveto.result outcome=logout immune_restored=true`.
3. `.bots login Vpdkrunf` at 18:05:56 -> no `Travel.moveto.*` event after it (the stale job is gone).
4. `.bots goal Vpdkrunf questing` at 18:07:07 -> the AI ticks: `Guide.selection.selected`, `Combat.target.decision`,
   `Travel.plan.planned` within 4 ms, then `Guide.step.failed no_route` (Chromie Time step 2, map 609 -> 0; the same
   stop Vpdkrune hit on base 9419ab349a, run 1, not this change).

The events are in the event log only: `BotEvent::Emit` pushes to `bots-events.sqlite`, it writes no Bots.log line.
Rows: `teardown-events.txt`. Raw file: `RAW-WINDOWS.md`.
