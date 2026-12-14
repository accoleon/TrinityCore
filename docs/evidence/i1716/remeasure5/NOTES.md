Remeasure 5: four concurrent raid finder Nek'zali (3470) raids on slice i1716m6b (branch slice/i1716m6b, tree 5dda60c47f, evidence-only, no C++/SQL change). bots.conf of the slice: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1 (set, worldserver restarted, then staged).

Staging: remeasure5.stage = remeasure4.stage with the Arms block of each roster replaced by the median Arms player block (arms2/median.stage for suffix p and q, arms2/qd8-median.stage for suffix cx and cy; names respelled per copy; the block carries its own flask `.bots give`). 834 lines, 834 ok, 0 failed, 0 refused. Roster files cx/cy/p/q.stage are the four parts of remeasure5.stage (used for `--stage`). Re-pull copies: cx-repull-r, cy-repull-s, q-repull-r (`stack.sh stage --suffix`). Server.log closed kill lines: closed-kill-lines.txt.

Kills (25 players each, 0 deaths):
| copy | roster | enc | kill s | band s | targets | r4 kill s / targets |
| c-x first | Qd8#22 cx | 2 | 163.1 | 192.0-240.0 faster | 16 | |
| c-x re-pull (suffix r) | | 9 | 166.8 | faster, used in tables | 16 | 193.1 |
| c-y first | Qd8#22 cy | 1 | 164.9 | faster | 15 | |
| c-y re-pull (suffix s) | | 10 | 170.8 | faster, used in tables | 16 | 219.5 |
| d-p | Yr#1 p | 3 | 159.6 | 156.1-195.2 in band | 16 | 165.1 / 17 |
| d-q first | Yr#1 q | 4 | 146.8 | faster | 10 | 145.1 / 9 |
| d-q re-pull (suffix r) | | 8 | 151.8 | faster, used in tables | 19 | 146.5 / 9 |
Three of four copies kill faster than the reference band after their one re-pull. First pulls are kept as *-outofband-first-*. Target counts rose (Nek'zali planner, item 1777a): d-q 9-10 -> 19 in the re-pull.

Files: <copy>-ref-players.{txt,json} = `telemetry encounter <id> --ref <Qd8PDF6ZC7MtLWXG#22 | YrXcwT3CxzbGtPQg#1> --players --stage <roster>.stage`; <copy>-wcl.{txt,json} = `telemetry encounter <id> --wcl --difficulty raid-finder`; summarize.py (python3 -I summarize.py <dir of remeasure4 outputs>) writes summary.txt (spec table with verdicts, remeasure 4 beside, failing specs, sorted gap, top 3 abilities of failing specs). Healers: ratio of raid healing share (bot hps / raid hps over reference player hps / reference raid hps), total healing in the `tot med` column. Damage specs ratios are sums of dps over the spec's bots (remeasure 4 recomputed the same way, so its numbers differ slightly from remeasure4/summary.txt).

Odd in staging: (1) slice/i1716m6 could not be recreated after a rm (queue landing hold on the branch name), the run uses i1716m6b; (2) a new slice starts with Bot.Stage.SkipFinderItemLevel = 0 and Bot.Raid.Enabled = 0 and the first stage run (with the conf off) failed two raid entries (dungeon locked for Kraenell), so the slice was rebuilt with the conf set before staging; (3) re-pull suffixes: cx+r and cy+r collide after the 12-character name cut (a Hornarbriscr), so the cy re-pull used suffix s; (4) earlier-wave copies re-queued into The Twin Fangs while the re-pulls ran (25-player pulls, not Nek'zali, excluded).
