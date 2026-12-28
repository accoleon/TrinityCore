# Raw windows

| file | what | md5 |
|---|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i2041m/bots-events.sqlite.zst` | every bot event of the slice's runs; `quests.txt` and `routes.txt` read it from t = 1798487170000 on | 98b92b03e43555b37ea3c73473b04089 |
| `/home/accoleon/wowmidnight-runtime/evidence/i2041m/bots-events-final.sqlite.zst` | every bot event of the rebased branch's two waves (`D*` bots from t = 1798491945000, `E*` bots from t = 1798492446000 on the final build) | a6e4e90facd8ec6c41045406e653bb83 |

`zones.stage` is the wave: one bot per quest and four route bots. Suffixes in `quests.txt`: `q` the whole file; `r`, `s`, `t`, `u`, `v` new
bots of single quests on a later build. `quests-tip.txt`: `x` the 26 quest bots and `y` three bots of 39860 on the last C++ of the branch. `rows.check` is run with `tools/observe/observe <slice> check --since-boot`; its output is `rows.check.txt`.

`wave.stage` is the final wave, `wave-39780.stage` two more copies of 39780, `relog.stage` the bot that logs out and in with 39776 open; `quests-final.txt` holds their turn-ins.
