# Raw windows (archived outside the tree)

| path | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh5/bots-events-kills.sqlite | 951f4080f6d9846ac7c3158900ac0339 | slice i1763enh5 event log (sqlite `.backup`): the solo window of Brebroularx (guid 91) and nine raid finder encounters of `docs/reference/wcl/3470-raid-finder-nekzali.stage` (suffixes a-i) |

Windows in that log (encounter id, bot, guid, build):

| encounter | window (t ms) | bot (guid) | build | files |
|---|---|---|---|---|
| 1 | 1797148343789-1797148543435 | Brebroularxa (105) | bd4521edc6 | `kill-1-*.txt`, `encounter-1-ref.txt/.json` |
| 2 | 1797148402754-1797148612851 | Brebroularxb (130) | bd4521edc6 | `kill-2-*.txt`, `encounter-2-ref.txt/.json` |
| 3 | 1797149058615-1797149266844 | Brebroularxc (105) | 022c020633 | `kill-3-*.txt`, `encounter-3-ref.txt/.json` |
| 4 | 1797149140699-1797149342268 | Brebroularxd (130) | 022c020633 | `kill-4-*.txt`, `encounter-4-ref.txt/.json` |
| 5 | 1797149733641-1797149965395 | Brebroularxe (105) | db723bb2e2 | `kill-5-*.txt`, `encounter-5-ref.txt/.json` |
| 6 | 1797149844098-1797150049757 | Brebroularxf (130) | db723bb2e2 | `kill-6-*.txt`, `encounter-6-ref.txt/.json` |
| 7 | 1797150371770-1797150577514 | Brebroularxg (105) | baff01aa8c | `kill-7-*.txt`, `encounter-7-ref.txt/.json` |
| 8 | - | raid g | baff01aa8c | The Twin Fangs (3421), not measured |
| 9 | 1797151066114-1797151272683 | Brebroularxi (155) | baff01aa8c | `kill-9-*.txt`, `encounter-9-ref.txt/.json` |

Raid h never formed (Vlishougelsh was created on Getelsithh's online game account, roadmap item 1715); its bots
were deleted (`teardown-h.stage`) and raid i staged in its place. Bot guids repeat across suffixes because a deleted
bot's guid is reused; each encounter's window and bot name select the right rows.
