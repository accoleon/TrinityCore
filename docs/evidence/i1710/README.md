# The Lost Explorers (DungeonEncounter 3497): one shared health pool

Slice `i1710`, raid finder wing 3318 (The Lost Explorers then Sszorak), `Bot.Raid.PartiesPerWing = 3`.

## Retail health

`wcl/explorers.py` (output `wcl/explorers.out`) reads four retail raid finder kills (Warcraft Logs v2): each explorer
(First Mate Nema 261835, Scrollsage Epu 261843, Trader Gebbo 261848; ours First Mate Nama, Scrollsage Iku) has
`maxHitPoints` 429,342,300 at 25 players (411,834,600 at 24), the three health values move together through the
fight, and the damage the three take sums to one pool (VBwmFdhNpcCMWz9a#46: 118.9 M + 160.0 M + 163.7 M = 442.6 M
over 144.8 s). So the per-explorer health of `2026_12_09_01_world_venomous_abyss_creature_health.sql`
(HealthModifier 2317.4967, 429,342,300) is the retail value and stays; the defect was the missing shared pool:
`boss_lost_explorer::DamageTaken` now deals the damage one explorer takes to the other two.

## Pulls (fresh rosters, organic raid finder runs)

| pull | roster | kill | deaths |
|---|---|---|---|
| 1 | sj (25) | 136.3 s | 0 |
| 2 | sk (24, no Kevynsk) + Yvessl | 151.8 s | 0 |
| 3 | sl (24) + one sm bot | 152.4 s | 0 |

Median 151.8 s against the Warcraft Logs raid finder median 154 s (target 192 s). Reports: `pull-3497-N.txt/json`
(`telemetry i1710 encounter N --wcl`). Acceptance: `acceptance.check` -> `acceptance.out`.

Staging: `wing1-sj/sk/sl/sm.stage` (copies of `i1385/run59-gear` rosters; `sm` is `sl` under a new suffix),
`release-*.stage`. Kevynsk was created on game account 118 beside Fanleysk and could not log in, so the sk roster
was released and `sm` staged; the raid finder had already formed the sk raid with one sl bot in its place.
