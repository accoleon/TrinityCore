# i1782d: kick orders on Den of Nalorakk Normal trash (item 1782)

Staging as i1777k: `docs/evidence/i1748a/dungeon-party.stage` with `--suffix`, bots.conf AutoLogin 0/5,
SkipFinderItemLevel 1, QueueWithoutPlayer 1, DungeonId 3051, CombatMetrics 1, SpellHits 1; PartiesPerDungeon 3 (three
parties in one wave instead of two, for more Healing Breeze casts). Every side is three Finder runs in fresh instances.

- `kick_stats.py FILE [--since-ms T]`: per spell the kick orders issued and their final state, the kicks with no order
  (own), the casts that went off (`Combat|timeline|enemy_cast`), the creature heal (`enemy_heal`), and the run ends.
- `classify_hb.py FILE`: each Healing Breeze 1297696 order, its final state and what followed on the caster.

## The 10 Healing Breeze orders of i1777k that did not land (`i1777k-healing-breeze-orders.txt`)

All 16 orders were accepted; none was refused, fired late, missed, out of range, on cooldown, on a wrong target or at
an immune caster. Every one of the 10 was a *predicted* order (`cast_id 0`), issued 2.3-2.5 s before the SmartAI
timer's due time (the timeline lists a cast once its land time is inside the 6 s horizon):

| class | orders | count |
|---|---|---|
| cancelled `not_cast`: the cast came later than due + 2 s (SmartScript holds a due cast while the caster casts Earth Bolt, or a kick's school lockout fails it), so the order was cancelled and the same cast re-ordered | p1 #13, p1 #24, p1 #28, p2 #32 | 4 |
| cancelled `not_cast`: the predicted cast never came | p2 #37 | 1 |
| cancelled `caster_dead`: the pack died before the predicted cast started (#17, #15, #30 past their due time, held the same way) | p1 #17, p1 #20, p2 #15, p2 #30, p1 #29 | 5 |

A second cause the before run shows: Healing Breeze heals through `SPELL_AURA_OBS_MOD_HEALTH`, which `HealEffectName`
did not read, so its kick danger was 4 with no damage target and its open cast bar was never a timeline entry. An open
Healing Breeze got no order; only a predicted order standing at its start kicked it (before: 3 casts went off with no
order, 1.05 M healing).

## Changes

1. `HealEffectName`: OBS_MOD_HEALTH is a heal (danger 2; the open cast bar is listed and ordered).
2. `CollectPredictedCasts`: a creature's SmartAI casts are chained in due order (each after the cast in progress and the
   casts due before it) and (after 2) wait out a school lockout on their spell.
3. `Lane::Sweep`: an unbound order follows the due time the timeline reads now (for 8 s after its issue).
4. `PlanKicks`: a SmartAI timer's cast (`Need::Timer`) is ordered within 800 ms of its due time (plus the shortest
   step-in walk); (after 2) before that, its kicker is held in the pass so lower casts do not spend it. Boss predictions
   unchanged.
5. The snapshot drops a SmartAI timer's cast whose caster the party's last 5 s of damage kills before it is due.
6. `BotHealPredict::NoteCast` / `NoteEnemyHeal`: `Combat|timeline|enemy_cast` and `enemy_heal` events in dungeons (the
   measurement).

## Results (three runs a side; `*-kicks.txt`)

Orders issued / landed (land %) and casts that went off (completed). After 3 runs the after 2 planner with the
`kick_unassigned` event only.

| spell | i1777k (2 runs) | before | completed | after 1 | completed | after 2 | completed | after 3 | completed |
|---|---|---|---|---|---|---|---|---|---|
| Healing Breeze 1297696 | 16/6 (38%) | 13/2 (15%), +1 own | 3 | 12/8 (67%) | 4 | 5/5 (100%) | 5 | 13/11 (85%) | 2 |
| Earth Bolt 1241214 | 43/22 (51%) | 72/37 (51%) | 13 | 51/37 (73%) | 18 | 45/40 (89%) | 11 | 46/34 (74%) | 13 |
| Lightning Bolt | 18/8 (44%) | 26/13 (50%) | 1 | 22/17 (77%) | 0 | 24/17 (71%) | 0 | 18/14 (78%) | 0 |
| Arc Lightning | 10/3 (30%) | 7/4 (57%) | 1 | 4/3 (75%) | 0 | 2/2 (100%) | 0 | 7/5 (71%) | 0 |
| Frigid Roar (Sentinel of Winter) | 11/8 (73%) | 19/14 (74%) | 3 | 17/16 (94%) | 1 | 19/15 (79%) | 2 | 18/14 (78%) | 4 |

Healing Breeze pooled over after 2 + after 3 (one build): 18 orders, 16 landed (89%); the 2 not landed were predicted
orders whose caster died before the cast. Healing Breeze healing done: before 1,053,417 (3 casts), after 1 4,045,001
(4), after 2 3,502,243 (5), after 3 2,078,818 (2). Runs: before 1487 / 1537 / 1548 s, after 1 1499 / 1527 / 1545 s,
after 2 1470 / 1475 / 1487 s, after 3 1455 / 1501 / 1512 s; every run 3/3 bosses, 0 deaths, 0 wipes.

## What is left: casts no kicker can take (`after3-kick-unassigned.txt`)

After 2 had five Healing Breeze casts go off with the cast bar listed and no order. After 3's `kick_unassigned` rows
(27: 24 Earth Bolt, 3 Healing Breeze) name the reason per kicker: in the packs of three or four Earthwhisper Tenders
(guids 114, 115, 141, 133) every interrupt of the party is on cooldown (`cooldown`, 15-24 s interrupts) or the melee
kickers (Guardian druid, Frost death knight) stand out of reach of a Tender casting from range (`out_of_reach`). The
kicker hold covers only the timeline's 6 s horizon, so interrupts spent on Earth Bolts 6-20 s earlier are gone when a
Healing Breeze starts. That is kick capacity against a pack, not an order that failed.

