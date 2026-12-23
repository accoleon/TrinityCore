# i1378wq: world quest conditions, and the Prey bot's world quest

| fact | source |
|---|---|
| 260 of the 263 loaded world quests have a PlayerCondition (`QuestV2CliTask` field 5); the server applies it wherever a world quest is taken | `world_quest_condition_rows.py`; `check.txt` line 2 |
| Parts the server cannot evaluate count as met, and are logged at startup: a completed quest without a starter here, a world state expression without a value or with a stub function, a modifier type that is not implemented (110, 370) | `Server.log`, "has parts that count as met" |
| The Prey conditions read data elements 141 (zone) and 144 (stage Hunting); the server already sends both | `map-without-hunt.test`, `map-with-hunt.test`: exit 0 each, same character |
| A bot without a hunt enters the area of 96591 and gets no quest; its guide passes the row at once | `check.txt` lines 3 and 4 |
| Venom Ambush from the start (13 kills) gives 18 progress in 91 s (Harandar); the hunt's objects give 28 per minute (median of 17 hunts), 18 in 38 s | `hunts.txt` |
| The rule takes the quest when 18 progress at the bot's own pace take longer than the way plus the kills left at 7 s each: a quest from the start is refused, one with 2 kills left is taken | `hunts.txt`, "the choice" |

`worldquest-1378.stage` is the staging the task named (wave b; its build still had an earlier rule that took the quest from the
start). `worldquest-choice-1378.stage` is the last wave: four bots start with the quest at 85 percent, four without it.
Wave c is that wave with the counts misplaced by the stage file, so every bot refused the quest: eight hunts without it.
Wqvoidb did the quest in wave b, 206 s, but a restart cut its hunt, so it is not in the table.
`hunt_table.py <bots-events.sqlite>` prints the table; `dberrors.txt` compares DBErrors.log with the base. Pictures and logs: `RAW-WINDOWS.md`.
