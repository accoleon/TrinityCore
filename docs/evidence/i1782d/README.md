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
   casts due before it) and wait out a school lockout on their spell.
3. `Lane::Sweep`: an unbound order follows the due time the timeline reads now (for 8 s after its issue).
4. `PlanKicks`: a SmartAI timer's cast (`Need::Timer`) is ordered within 800 ms of its due time (plus the shortest
   step-in walk); before that, its kicker is held in the pass so lower casts do not spend it. Boss predictions unchanged.
5. The snapshot drops a SmartAI timer's cast whose caster the party's last 5 s of damage kills before it is due.
6. `BotHealPredict::NoteCast` / `NoteEnemyHeal`: `Combat|timeline|enemy_cast` and `enemy_heal` events in dungeons (the
   measurement).

## Results

See `before-kicks.txt`, `after1-kicks.txt` (changes 1-3, 5, 6 and the lead without the hold), `after2-kicks.txt`
(all changes). Raw windows: `RAW-WINDOWS.md`.
