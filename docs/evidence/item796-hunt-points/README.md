# item 796 phase 2 - bound hunts rotate over hunt points

Slice slice-796, bot Berniy (dwarf hunter, level 8), quest 52, guide `Elwynn Forest (1-70)` step_order 51
(route index 118, bound rows 118 Prowler / 119 Gray Forest Wolf; group points: the guide point 80.9,61.5 and
one zygor point 87.8,64.7 = (-9437.139,-1511.978)).

| acceptance | result |
|---|---|
| load line = table counts = compile totals | pass (`load.check` 5/5; compile `hunt points: zygor=625 spawns=15778 unresolved=2 rows=5025`) |
| `hunt point k/N (zygor) -> (x,y,z)` within 30 yd of (-9437.139,-1511.978) | pass: `hunt point 2/2 (zygor) -> (-9437.1,-1512.0,67.9)` |
| bot position within 30 yd of that point after the line | fail: the bot engaged prowlers within 120 yd of point 2 on the way (closest poll 85.0 yd) and quest 52's 8 prowlers completed the group before it arrived |
| first respawn wait after `all N hunt points empty` | not observed: no `all N` line (camp 1 holds 4 prowlers, point 2 holds 9, the objective needs 8); 0 respawn-wait lines for the bot with the rotation on (fixed binary) |
| counterfactual HuntPoints=0 | pass: wait line at (-9363.3,-1267.7), 0 hunt point lines |
| DBErrors bot_guide_step_point | pass: 0 |
