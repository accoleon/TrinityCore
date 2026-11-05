# Item 934 - possessed-unit pet actions (DK quest 12641, Eye of Acherus)

Slice `slice-i934`. Bots: Dkhorde (orc DK, guid 42, Horde route) and Dkally (human DK, guid 43, Alliance route), both
`.bots create` + `mode staged`, staged with the brief's lines:
`.bots resume`, `.bots goal questing`, `.bots guide stage <bot> 10 Leveling Guides\Starter Guides\Death Knight Starter`,
`.bots quest <bot> remove 12641`, `.bots quest <bot> add 12641` (2026-11-05T23:31:45Z).

## Result
`tools/observe/observe slice-i934 check --since-boot <tree>/docs/evidence/i934-eye-of-acherus/acceptance.check`
-> 12 passed, 0 failed (12641 rewarded for both, 4 `credited` lines per bot, route cursor step_order 18 > 14,
0 `objective_no_credit` for 12641, the migration's `updates` row, the compiled rows). The 8 credits landed within
2 min 12 s of staging (`acceptance-run-lines.txt`).

## What the core does (brief question 3)
The possessing player is credited by the core: no core fix. 51974 (effect 134 KILL_CREDIT2, ImplicitTarget 27
TARGET_UNIT_MASTER) resolves to `m_caster->GetCharmerOrOwner()` (Spell.cpp:1747); a credit can only reach the player
when 51858 is cast by the Eye (charmer = the player). Each firing of slot 1 credited the objective of the bunny it was
fired at. `GetCharmerOrOwnerOrOwnGUID` (item 911) is not on this path (TARGET_UNIT_MASTER uses GetCharmerOrOwner).

## Defects found on the way
1. The compiler dropped `|havebuff` and `|petaction` (rows 12980 / 12981-12984): fixed in `compile_guides.patch`
   (root `tools/guide-compiler`, the main session's to apply): `|havebuff [n ]name##spell` adds `havebuff(spell[,n])`
   to the line's complete texts (the aura leaf); `|petaction N` (numeric) is `bot_guide_step.pet_action` behind
   `--pet-action-column`, which `import-routes.sh` passes when the column exists. `tests/test_item934.py` (5 tests);
   `tests/selftest.sh` all green.
2. The possession is the body's channel: 51852 stays CURRENT_CHANNELED_SPELL while the Eye is possessed, so the
   controller's cast gate (`bot->HasUnitState(UNIT_STATE_CASTING)`, "a cast in flight must not be disturbed") returned
   every tick (`bots-window-cast-gate-diagnosis.log`). DrivePossessedUnit runs ahead of that gate.
3. The brief's staging order: `.bots guide stage` then `.bots quest remove/add` let the skip pass run while 12641 was
   absent from the log and carry the cursor past the staged step (to index 37, a 12657 turn-in, on one run). A
   `.bots quest add|complete|reward|remove` within 60 s of a stage now applies the stage again ("cursor back at the
   staged step_order 10 (index 24; it was at index 31)"). The live vplan uses the same order.
