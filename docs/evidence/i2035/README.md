# Bound talk row on a spell-click item source

Staged test (`drained-wyrm.stage`, three level 80 bots on Zygor step 34 of Eversong Woods (Full Zone); one
starts 143 yd out and rides in). All three spell-click the creature (`item_spell_click`, spell 1237139), fill
objective 461913 (item 244407), finish the row and open Zygor step 35. The three staged
bots have no `talk_target_unusable` and no `objective_no_credit` event; the boot's other bots have them on other quests. Event lines: `step34-events.txt` (step 58/60 are route indexes).
Raw event log: `RAW-WINDOWS.md`.

Out of scope, seen: on step 35 the objective 461907 (creature 245078, no spawn) is credited by the mechanic skip.
