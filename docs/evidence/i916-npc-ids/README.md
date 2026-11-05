# item 916 phase 2 - bot_guide_step.npc_ids on a slice

Routes compiled with `--npc-ids-column` against the slice world DB and imported with
`DB_CONTAINER=wow-slice-i916-db GUIDE_OUT=<slice>/guide-routes tools/guide-compiler/import-routes.sh`
(the root `import-routes.sh` does not pass `--npc-ids-column` yet; that one-line change is the main session's).

- Baseline (run 2, routes imported before the column, kill row without event fields): Horde DK `Dkhorde`
  click 191577 `used_no_credit`, kill row 29565 `credits_nothing`/`not_an_objective`, step failed
  `interaction_no_credit` twice, bot stopped (bot-events.log, 16:06:29-16:06:30 UTC).
- After import + restart (run 3): Dkhorde (Horde row names only 29565) and Dkally (Alliance row 29565,29567,
  unstaged natural route) each: `scripted event click:191577 for quest 12848 started`, `ended
  (targets_attackable)`, attack `Unworthy Initiate (entry 29567)`, objective 29519 0->1, 12848 turned in.
- `acceptance.check`: 9/9 PASS (`observe slice-i916 check --since-boot`).
- Stormsong 51278 order 446 (multi-id credit): not proven. Fresh created bots (warrior 32/60/70, paladin 45, no
  gear) die to the 137215/137188 camps (`step_kills_bot`); the target layer did pick 137215 as an
  objective target (`objective_area` engage, objective:true) but no kill landed, so no credit and no baseline.
