# item 668 - conjure rungs, staged proof (slice-i668)

Bots: Paul guid 29 (mage, frost, L11 in the slice template), Alex guid 30 (warlock, affliction, L17); pool
Min/Max = 9 so both log in (roster order 22..30). Neither in a group (`group_member` empty for 29/30).

Baseline (after `saveall`): 80610 / 5512 / 235895 carried = 0 for both. Paul carried water 159 x11 and no food,
so `carries(food) == 0` held without a destroy step (no characters write was made).

1. `.bots rest Paul 60` -> `Paul' conjured: spell 190336 -> item 80610 x20`.
2. `.bots set Paul power 0 321` (30 % of 1070), `.bots set Paul hp 50`, `.bots rest Paul 60` ->
   `Paul' consumable used: drink item 80610 'Conjured Mana Pudding'` (the drink rung fired already inside the
   step-1 window, which was still open when the power was set).
3. `.bots rest Alex 60` -> `Alex' conjured: spell 6201 -> item 5512 x1` (no 235895 Bloodstone made; the
   healthstone classifier was not changed).
4. Alex was step-stopped (`objective_no_credit`, quest 26257) and logged out after step 3: `.bots resume Alex`,
   `.bots login Alex`. A plain `.bots summon Alex 589 30` (and with dmgMult 6) ended at hp 66 % (the bot
   kites from range); `.bots set Alex hp 40` + `.bots summon Alex 589 30 6` ->
   `Alex' consumable used: healthstone item 5512 'Healthstone', hp 33%`.
   Creature pick (Defias Pillager 589, Westfall, ContentTuning 6, faction 17):
   `SELECT ct.entry, ct.name, ct.faction, d.ContentTuningID FROM creature_template ct LEFT JOIN creature_template_difficulty d ON d.Entry=ct.entry AND d.DifficultyID=0 WHERE ct.name IN ('Defias Pillager','Defias Looter','Riverpaw Gnoll','Defias Highwayman','Harvest Reaper','Riverpaw Scout')`
5. Healthstone 5512 has 3 charges: after the use it stays in the bag (`item_instance` charges -2), so
   `carries(healthstone)` stays 1. A restock `.bots rest Alex 30` made no conjure. Counterfactual
   `.bots rest Paul 60` (80610 x19) + `.bots rest Alex 60` (5512 x1): both windows held 60.7 s, 0 `conjured:`.

Observed, not changed (item 666 surface): inside one rest the drink rung used 159, then 80610, then 159 again
within a few seconds (`drinking` follows the last drink spell only; 159 outranks 80610 in `Strength`).

## Run 3 - food/drink gates (acceptance fail)
Gates changed (IsEating = any OBS_MOD_HEALTH aura but Recuperate's heal; IsDrinking = any OBS_MOD_POWER mana aura;
heal id from 1231411's TRIGGER_SPELL effect). Step-4 rest (hp 30 %, mana 35 %, 159 + 80610 carried):
Recuperate cast at hp 30, then **no** consumable line while heal 1231418 was up (~10 s, hp 30 -> 88), neither food
(hp < 80) nor drink (mana < 60); the drink rung fired the moment the heal ended (`hp 88%, mana 55%, recuperate 0`,
water 159). No `consumable none` line for food/drink this boot, so `BotConsumables::Use` was never called during the
heal: the ladder does not reach rungs 31/32 while 1231418 is up. Same in all four Recuperate windows this boot (every
food/drink use reads `recuperate 0`). Hypothesis to test next: `BotRotationMgr::UpdateBot` returns at the
`UNIT_STATE_CASTING` gate (diag 1 "casting/channeling", BotRotationMgr.cpp ~6447) while Recuperate's heal runs;
`Bot.Rotation.Debug`'s diag is log-once per bot+code, so this run could not attribute the idle tick.

## Run 4 - eat/drink before Recuperate, campfire exit (boot 23:02:58Z, binary 735bdc3e58)
Code: `at_gen_recuperate` (spell_generic.cpp, AreaTriggerAI::OnUnitExit removes 1231411 when the unit is the
caster), world migration `2026_10_27_01_world_recuperate_campfire.sql` (ScriptName on areatrigger_create_properties 38187).
Bots.log line numbers below are from the current boot (archived run4-Bots.log).
- Run 1 staging repeated: 491 Paul conjured 80610 x20, 493 Alex conjured 5512, 977 Alex healthstone (summon 589).
  Alex logs out after each rest start (step-stop quest 26257, objective 256435 has no spawn) and the pool logs him
  back in with the rest counter reset, so `rest id 2/1` at health 100% never appears for Alex; Paul's second rest
  began at 93% after a fight (737). acceptance.check row 8 fails on this text only; conjured: == 2 holds (no extra conjure).
- (A) 1063 drink 159 at hp 100 / mana 32 (bot reacted between `.bots set power` and `.bots set hp`), 1064 food 80610
  hp 30 recuperate 0, 1065 recuperate success resting 1 hp 30, 1069 rest forced id 3, 1143 rest ended mana 31 -> 99,
  consumed both, no drink line in 1064..1143. Aura read 23:09:46: 167152 present (14.3 s), 1231418 present (3.4 s).
  A re-run with hp set first (rest id 4, 1218..1258) used no rung at all: health 35 -> 100 and mana 32 -> 100 by
  plain regen, recuperate no, consumed -. Not explained in this run.
- (B) 1446 Alex drink 159 hp 98 mana 33, 1454 food 4540 hp 30, 1455 recuperate success resting 1. Alex's forced
  rest (1457) was cut short by a Coyote Packleader fight, so it has no `rest ended` line.
- (C) see run4-aura-reads.log: first cast 1324 (~23:13:27.35), 1231411 present at +4 s and +15 s in place, teleport 5 yd
  at 23:13:45 -> absent at 23:13:45.97; second cast 1370 (~23:13:55.37), 28.0 s after the first.
- check: acceptance-food-drink.check 9/9 PASS; acceptance.check 6/7 (row 8 above). Server.log ASSERT|Crash 0.
