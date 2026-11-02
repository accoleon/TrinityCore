# Area loot for the bot's corpse queue - slice evidence

Slice `slice-812-aeloot`. Bots: `Aelmage` (guid 38, human mage, ranged stand-and-pull) and `Aelwarr` (guid 39,
human warrior, melee), level 8-9, created with `.bots create`, mode `staged`.

## Camp (read on the slice)

```
observe slice-812-aeloot db "SELECT id, guide, step_order, action, quest_id, objective_index, item_id, npc_id, x, y, world_x, world_y, map_id FROM bot_guide_step WHERE quest_id=46 AND guide LIKE '%lwynn%' ORDER BY step_order"
23319 ...Elwynn Forest (1-70) 50 kill    46 1 NULL 46  77.6 59 -9305.21 -1157.95 0
23320 ...Elwynn Forest (1-70) 50 collect 46 1 780  NULL 77.6 59 -9305.21 -1157.95 0
observe slice-812-aeloot db "SELECT COUNT(*) FROM bot_guide_step_point p JOIN bot_guide_step s ON s.id=p.step_id WHERE s.quest_id=46"   -> 0
observe slice-812-aeloot db --database world "SELECT id, ROUND(position_x,1), ROUND(position_y,1), ROUND(position_z,1) FROM creature WHERE id IN (46,732) AND map=0 AND POW(position_x+9305,2)+POW(position_y+1158,2) < 100*100"
  -> 9 x entry 46, 10 x entry 732 within 100 yd of (-9305, -1158)
```

`.bots guide stage <bot> 50 <Elwynn key>` reports `step_order 50 (index 116)`.

## Staging (per bot, per run)

`.bots quest <bot> remove 46`, `.bots quest <bot> add 46`, `.bots guide stage <bot> 50 <key>`,
`.bots teleport <bot> -9345 -1150` (the camp's west edge). The quest must be reset before the stage: staged
first, a completed quest 46 advances the bound step at once.

## Runs

| run | Bot.Loot.Area | binary | bot | camp stint (Combat.target.area, step 116) | yd/kill |
|---|---|---|---|---|---|
| A (event run 2) | 1 | 7843a67c64 | Aelmage | 158.7 yd, 12 kills | 13.2 |
| A | 1 | 7843a67c64 | Aelwarr | 208.0 yd, 11 kills | 18.9 |
| CF (event run 3) | 0 | d58ef87320 | Aelmage | 0.8 + 103.4 yd, 1 + 16 kills | 6.1 |
| CF | 0 | d58ef87320 | Aelwarr | 187.5 yd, 10 kills | 18.8 |
| B (event run 4) | 1 | d58ef87320 | Aelmage | 129.8 yd, 13 kills | 10.0 |
| B | 1 | d58ef87320 | Aelwarr | 178.8 + 107.8 yd, 7 + 3 kills | 28.7 |

Run A's pass lines carry a stale `yd walked` on 0-leg passes (fixed in d58ef87320); its stint yards are the
Odometer's and are unaffected.

Run B pass totals (`Items.loot.pass`, id > 1913): Aelmage 21 passes, 25 corpses, 4 legs (max 1), 22.5 yd,
8 `quest_item`; Aelwarr 14 passes, 17 corpses, 1 leg, 8.6 yd, 8 `quest_item`. Average corpses per pass 1.22
(the vplan query on the slice: `36|1.22`). Bots.log since boot: 42 `looted` lines = 42 pass corpses, 40 of them
murlocs; 0 `walking to loot '` diag lines; 0 passes with 2+ legs.

Counterfactual (Area = 0) since its boot: 0 `loot pass` lines, 83 `looted` lines, `walking to loot '` diag
legs present (3; DiagStep logs each distinct corpse name once per step).

## Acceptance

`observe slice-812-aeloot check --since-boot docs/evidence/812-area-loot/area-loot.check`: 7 passed, 0 failed
(observables 1, 2's leg rule, 4). Observable 3 fails: area loot's camp yd/kill (13.2/18.9, 10.0/28.7) is not
lower than the counterfactual's (6.1/18.8). The loot legs are a small share of the stint: run B's passes
walked 31 yd over 23 stint kills (~1.3 yd/kill), while the stint total is 10-29 yd/kill, which the objective
approach, stand-off and retreats dominate. With the lull timing unchanged, a pass runs after nearly every
kill, so the queue rarely holds more than one corpse (1.22 per pass), and there is little walking for
area loot to remove.
