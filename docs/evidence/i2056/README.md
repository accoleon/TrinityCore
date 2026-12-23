# Item 2056: Harandar quest 86914

Migration `sql/updates/world/master/2026_12_26_01_world_harandar_tending_to_harmara.sql` and
`src/server/game/Bots/BotQuestMgrActions.cpp`. Telemetry: the slice's `logs/worldserver/bots-events.sqlite`.

World data: updater row RELEASED, 10 / 13 / 11 spawns, no DBErrors line for the new rows.

## Wave 1, SQL only: not passed

- Harlanda (`i2056.stage`, guid 95, talk row, Zygor step 42): 12 `spell_click` events, 8 refused at once; objective
  461326 raised 3 times by the click spell and 7 times by the bot's direct credit. Spell 1224416 has a melee range
  (5 yd between the centres); the bot clicked from its interaction range, up to 6.5 yd.
- Harmond (guid 96, objective row): 523801 raised 457579 to 10, then the row waited 180 s and failed: every bloom in
  reach was spent for the bot and the row tried no other part of the bar (`i2056-botb-restage.stage`: same).

## Wave 2, SQL and C++: passed

- Harlanda: 10 `spell_click` events, 10 credits, no `bound_step` credit; objectives done at 210 s, turned in at 221 s.
- Harveld (`i2056-objects.stage`, guid 97, a new character on the objective row): 11 uses of 523801 and 4 of 508743,
  15 credits by the use; bar full at 210 s.
- Harmond held the finished objective of wave 1, so its guide skipped the row: a staging defect, not a result.
- No event names Swiftsting 240871: its fight after a use of 508743 is not shown.
