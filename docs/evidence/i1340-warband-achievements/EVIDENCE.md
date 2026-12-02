# i1340 - warband (Battle.net account) achievements

Account-flagged achievements and account criteria progress are held per Battle.net account
(`WarbandAchievementData`, auth tables `battlenet_account_achievement` / `_progress`). Slice-i1340,
branch `slice/slice-i1340`, binary rev aa6b87fba889. Key lines: `key-lines.txt`; raw logs: `RAW-WINDOWS.md`;
DB acceptance: `acceptance.check` (`observe slice-i1340 check <file>`: 9 PASS).

| step | result | proof |
|---|---|---|
| A | pass | Agdem (85, no 62147, not on 91958) refused map 2825 difficulty 1: MapDifficultyXCondition 4045 |
| B | pass | Phillip reaches 88, `Warband achievement 62147 earned`, auth row (2, 62147); Agdem, same session, teleports into 2825 |
| C | pass | after restart the load line reports 34 achievements; Agdem logs in on 2825 and re-enters it from map 0 |
| D | pass | 973 / criteria 4984: Phillip 3 + Agdem 2 = warband 5, 973 earned by Agdem |
| E | pass | 34 sessions of Battle.net account 2 for 13 min, 0 DBErrors lines for the new tables, 0 asserts |

The stored map of Agdem is not checked: the bot framework sends a bot parked alone in an instance home
after about a minute (`Group.run.leave` why=parked), which is its stranded-member rule, not this change.
