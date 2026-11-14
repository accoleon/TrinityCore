# boss-event-1028 - re-run 2: a cast's hit is its end plus the missile flight

Fix (commit ede70fe4f1, BotRotationMgr.cpp): `SpellHitDelayMs` follows `Spell::AddUnitTarget` (LaunchDelay; plus
max(Speed, MinDuration) s with SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC, else max(max(dist, 5 yd)/Speed, MinDuration);
0 for a self cast; distance caster -> member, or -> destination for an area cast bar). Used per member by the
cast-bar term (a), the predicted-cast term (c; boss_event and SmartAI), the `hit in X s` text (cast bars print it when
it is later than `in`), and the `enemy_timer` event (`land_ms` = cast end, `hit_ms` = first victim's hit, victims carry
`[hit_ms N; distance D]`). `LandMs` stays the cast end; the horizon and `sumWithinMs` compare the hit.

Staging: Halsey (Protection) + Korban (Discipline) as in run 1; `.bots place` only cross-map (entrance 66,2,-23 first,
then `.bots teleport` in-map). The Overheat room and Hogger's room could not be cleared from the console (the party
dies to the adds and respawns at the entrance), so the pulls had adds; the bots fought what attacked them.
An `enemycast 46264` in Westfall ran no boss events (no Fireball in 30 s), so it was not used.

## Accuracy (predicted hit = enemy_timer t + hit_ms, minus the nearest logged spellhit of the same cast)
| spell | victim | distance (yd, centre - reach) | predicted hit - logged hit | before the fix (`land_ms` only) |
|---|---|---|---|---|
| 12466 Fireball | Halsey | 1.0 | -13 ms | -221 |
| 12466 | Halsey | 0.0 | -6 ms | -214 |
| 12466 | Halsey | 0.4 | -1 ms | (cast end -209) |
| 12466 | Halsey | 0.0 | +1 ms | (cast end -207) |
| 12466 | Halsey | 0.0 | -659 ms (outlier; predicted 3.4 s ahead before the cast started, start slipped) | -867 |
| 12739 Shadow Bolt (47231, update_ic) | Korban | 6.6 | -59 ms | -395 |
Files: `oracle-12466.txt`, `oracle2-12466.txt`, `oracle-12466-earlier.txt`, `oracle-12739.txt`, `oracle2-12739.txt`
(`oracle2.py` nearest hit, `oracle3.py` latest prediction before each hit). Distance 0 means inside the caster's reach, so
the 5 yd floor (208 ms at 24 yd/s) applied.
Hogger Vicious Slice 86604 (speed 0): predicted 723358 + 2741 = 726099, spellhit 726100 (-1 ms): `hogger-shield-pair.txt`.

## Shield pair (Hogger, `hogger-shield-pair.txt`)
enemy_timer 86604 at 1794699723358 (cast_ms 2741, victim Korban), Power Word: Shield (17) cast on Korban in the same
millisecond (`rotation cast spell 17 on Korban`), hit at 1794699726100 `absorbed 0`: the shield was spent on the adds' melee
first (Korban was the victim of several adds; run 1's staging problem remains). `absorbed > 0` on the Slice is NOT shown.

## Not run in this run
Off arm (`Bot.Heal.IncomingPredict = 0`) and a cleared-room Overheat 86636 check: the time budget ran out. `boss-event.check`: 5/5 PASS.
Counts: 88 boss_event enemy_timer events since the fix boot, 31 carrying `hit_ms`.
