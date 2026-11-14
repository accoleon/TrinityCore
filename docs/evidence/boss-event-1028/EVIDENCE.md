# boss-event-1028 - predicted boss-script casts in the healer projection

Slice `slice-i1028`. Source `boss_event` in `CollectPredictedCasts` (BotRotationMgr.cpp); table `bot_boss_event_cast`
(migration `2026_11_14_02_characters_bot_boss_event_cast.sql`, 2034 rows, `compile_boss_events.py --check` exit 0).
Staging deviation: Rayna (guid 8) is not a roster bot in this clone, so the tank is Halsey (Warrior, Protection); Waylen
could not be placed (see Blockers in the report); party = Halsey (tank), Korban (Discipline 256, level 22).

- `boss-event.check`: 5/5 PASS (row count 2034, Hogger event 1 -> 86604, Overheat 3 rows, update row, startup line).
- `enemy-timer-boss_event.txt`: the `Combat.heal.enemy_timer` events (Hogger 46254, Lord Overheat 46264).
  Overheat 12466 event 3 victim, 86633 event 1 `random hostile` `split_over` 2, 86636 event 2 `area`.
- `enemy-timer-sfk-update_ic.txt`: item 995's SmartAI `update_ic` prediction for Shadowy Attendant 47231 still logs
  (event 1, spell 12739).
- `oracle.py`, `oracle-post-fix.txt`: each prediction's predicted hit time (`t + land_ms`) against the nearest logged
  `spellhit` (`kind=dmg`) of the same spell within 3 s (`Bot.Debug.SpellHits = 1`).

Accuracy (predicted land minus actual hit, ms; after the one-at-a-time event queue commit):
86633 -9, -3 (instant-to-hit 2 s cast); 86604 Vicious Slice -9 (first sample, 1.84 s ahead); Fireball 12466 -614, -215,
-213 and one +2395 that matched an earlier hit (no hit logged near its predicted time). The Fireball estimates run
200-600 ms early. Before that commit (events predicted independently) Fireball errors were -2237, -2534, -531, -602 ms.
Prediction lines are logged only when a healer's heal decision reads the projection, so not every cast has one.

Off arm (`Bot.Heal.IncomingPredict = 0`, restart): one Hogger pull, 8 Hogger `spellhit` rows, 8 Korban heal casts,
0 `enemy_timer` boss_event events, 0 heal casts naming `boss_event`.
