# Raw windows

| file | md5 | content |
|---|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i2041h/bots-events.sqlite.zst` | 881deb2fa34b13dde6bf60f7e2cc8133 | telemetry of every staged wave, `run_id` 1 to 10: 3 to 6 the earlier hunt waves, 9 the hunt-on wave and the sticky-row bots, 10 the hunt-off wave; `hunt_table.py <database> <run_id> [name prefix] [end ms]` prints the per-bot and per-quest tables |

`wave-on-table.txt`: `hunt_table.py <database> 9 Huntn 1798485470430`. `wave-off-table.txt`: `hunt_table.py <database> 10 Huntf 1798487515780`.
`sticky-events.txt`: hunt, quest, cursor and death events of the `Huntsick*` and `Huntambr*` bots of run 9.

Deaths over the whole 12-minute window (after a bot's objective is complete included): hunt on 2
(Huntndjab, on the later hunt rows of quests 65993 and 65992), hunt off 4.
