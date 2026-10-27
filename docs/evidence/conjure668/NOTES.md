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
