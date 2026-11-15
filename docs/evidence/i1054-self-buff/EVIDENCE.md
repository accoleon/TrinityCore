# Item 1054: self-buff guide `use` rows (Potion of Shrouding 58112 / aura 79528, quest 26290)

Slice `slice-i1054`, build `84e1dba91a` (worldserver banner `63c3d052e3e1+` = the same source, built before the commit).
Staging beyond the task block: `bot_guide_step` 26116 written through `./stack.sh db slice-i1054 "USE characters; UPDATE ..."`
(the guard refuses a schema-qualified `characters.` write), then a worldserver restart (`./dev-loop.sh --stack slice-i1054 --sql`).

## Finding
- Run 1 (the old binary, first boot): Halsey and Fanley both stopped `objective_no_credit` at step 114 - the defect.
- Run 3 (the fix): every self-buff use returned `cast_result 0` in area 5289 and the aura was read back on the next
  tick (`aura_up` per `used`, `key-rows.txt` counts). The row's own use (`self_buff`, Fanley index 112) cast at the row's
  inherited point (-11128.0, 568.1, 36.0), area 5289; no walk was needed.
- Halsey, staged inside the tower at step_order 54 without the aura: keep-up at (-11145.5, 553.3, 37.1), trigger 5994
  entered 22:16:28, objectives done 22:17:20, turned in to Agent Kearnen 7024 22:19:17.
- Staged death: two deaths at the tower front (area 40) at step 114, revive by offset, keep-up at (-11120.0, 573.3, 34.3)
  in area 5289 at 22:27:24 (and again on the stairs at 22:27:38, after the aura was lost again), 5994 at 22:27:52,
  objectives done 22:28:44, turned in 22:30:28. No `step_kills_bot`.
- Keep-up stops once 26290 is complete (`stopped`, quest_status 1).

## Not covered
- A bot already standing inside trigger 5994 when the aura comes up gets no new enter (BotMgr::ReportAreaTriggers sends
  enter once, as a client does): Fanley at login in run 3 (keep-up 22:13:46, inside since login) stopped
  `objective_no_credit` at 22:16:46. The slice's row 26118 has `event_trigger` NULL.
- `.bots hurt` never kills (it leaves 1 hp) and bot fall damage does not apply; the deaths came from a Mercenary at 1 hp
  (one world spawn, one `.bots enemycast Halsey 42656 0`), at the tower front: inside area 5289 the keep-up re-applied
  the aura before any hit landed.
