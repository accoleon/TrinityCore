# i1924a: a use row whose item teleports its caster to the row's point plans no trip

`StartStepTravel` returns without a trip when `UseItemTeleportsToRowPoint` holds (`BotQuestMgrUse.cpp`): a
`use` row whose carried item's on-use spell credits the row's open objective on the caster and teleports the
caster within 40 yd (2D) of the row's point on the bot's map. Event: `Guide.step.use_in_place`.

## Run

Build b0b1551a9ed6, one wave: `chromie.stage` (20 dwarf shadow priests 20, 10 gnome arcane mages 25 beside
Chromie), window staging 2026-12-22 20:36:59 PST to +360 s. Report: `chromie-report.sql` ->
`chromie-report.txt`. 15 bots took the Zygor Waking Shores guide, 15 the RestedXP guide.

| check | result |
|---|---|
| trips to (-8309, 336) with to_z < 120 | 0 (i1898a database: 19 of 41) |
| Zygor bots: use_in_place, item used beside Chromie, 451774 credited, landed (-8330, 320, 155.4), Wrathion, 65436 turned in | 15 of 15; step index 1 open to done 2.0-2.1 s |
| island_recovery, hop_failed, bot_stopped | none |
| RestedXP bots' trip to (-8308.8, 336.3, 155.4) | 15 of 15 arrived, 21.5-21.9 s |

## Other failures in the window, outside this change

- 14 RestedXP bots: step 8 (kill, quest 66577) `objective_no_credit` after 240000 ms. In the i1898a database
  step 8 is opened by 20 bots and done by none.
- 1 RestedXP bot (Hehm): steps 1-4 done within 2 ms with no talk credit, then `objective_no_credit` on 65436 at
  step 5. Cause not traced. None of those rows plans a trip through the new return: the bot stands at the point.
