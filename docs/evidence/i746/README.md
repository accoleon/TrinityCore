# item 746 proof (slice s746)
- Boot with Bot.Travel.Router=1: `BotRouter: loaded 1132 node(s) from 566 edge(s), ... 122 zone meta, 184 gate(s), 1968 uimap continent(s), 169 edge(s) skipped ... in 5 ms`; crashes/ASSERT/SIGSEGV/load failed = 0.
- `SELECT id, loc_uimap FROM bot_guide_step WHERE id IN (55016,55020,55021)` -> 2025, 2025, 2025; the 5 lines in shadow-5-lines.txt all say dest_ui=2025/1978 (route omitted).
- direct=1 lines: 0 of 8 shadow lines.
- Slice import (`import-routes.sh --compile`, 1:11 wall) gave SUM(notravel)=773, loc_uimap=181435, travelcfg=0, bot_guide_step rows 212249; brief expected 753/145588 (those counts are the leveling-only corpus of 152493 rows; the full import adds the 20 Daily |notravel).
