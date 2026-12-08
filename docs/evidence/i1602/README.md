# i1602 - grab_and_go break-off beside the objective's pack

Slice `slice-i1602`, bot `Guardtest` (level 61 Retribution, provision gear), quest 66556, The Azure Span guide,
Zygor step 379 (index 696), `kill Stormshackler Rynea##189391`; Kranac Sagesnow 189759 (elite) and two
Winterpelt Prisoners 189392 stand in her pack.

- `acceptance-timeline.txt`: the run from the staging at 08:33:40 PST: Kranac hits the bot at 08:33:53 while
  step 696 is open, no break-off; Rynea dies 08:33:59, `Guide.quest.objective` 427185 0->1, `Guide.step.done`
  696; Kranac dies 08:34:17 on step 697; no death; lowest bot_hp at a decision 75.5 (lowest heal-event
  target_hp_pct 68.3).
- Objective 427185 has the sequenced flag (Flags 3) behind 427297 (areatrigger 25117, a 10 yd sphere at the
  pack's centre, spawn 99450305): the run started with 427297 credited.
