# Subtlety rogue melee swing rate (slice-i1568)

Bot Phillip (rogue, `.character level` 90, `.bots spec subtlety`, `.bots gear provision mythic`: main hand 1.8 s, off hand 2.6 s),
goal none, attacked by `.bots summon Phillip 261477 5` (Venomfang Juggernaut) at Northshire.

Query: `sqlite3 -readonly logs/worldserver/bots-events.sqlite "select t from event where guid=12 and feature='damage' and type='done' and json_extract(payload,'$.kind')='melee' and t >= <T>"`

| build | window | swings | per s | mean gap | min gap |
|---|---|---|---|---|---|
| fixed, instrumented, after restart (relog) | 210.4 s | 228 | 1.08 (fight + idle) | 536 ms | 199 ms |
| fixed, clean build, after restart (relog) | 60.0 s | 116 | 1.93 | 522 ms | 199 ms |

Pre-fix the attack-speed multiplier fell to 0.15567 at the first fight (`RESET Phillip att 0 timer 280 base 1800 pct 0.15567045`)
and to 0.00092 while Slice and Dice was up (raw window in RAW-WINDOWS.md).
