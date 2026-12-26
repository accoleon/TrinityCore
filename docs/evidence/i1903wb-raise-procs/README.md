# Raised members under a strike, and item procs that wake the patrol

Den of Nalorakk +21. Two observables of i1903vu: a member accepts a battle resurrection and dies in the same second (xa at 1488 s, xh at 1033 s), and strikes of
worn items wake the patrolling Spirit of Hunger 11000565 in the second gather (xb, xf, xh). Base: 60e66865aa7. Played commits: ccdc5d1d957 (gathers), 94b94991445
(raises; the same code, evidence added).

## What the logs show

- Raised health: 60 percent (Raise Ally 61999, Intercession 391054) and 100 percent (Rebirth 20484); ours was 20 percent (`readers/log_raised_health.py`). In the spell data the
  first effect's 20 is the mana, the second effect's points are the health ("$s2% health and at least $s1% mana"). All twelve resurrections that count against the
  limit in combat carry a second effect with 35 to 100 points.
- Cast to first sign of life: median 2.02 s, 0.8 to 4.9 s; nobody raised died within 10 s (`readers/log_res.py`).
- The first burst of Cryo Surge 1239871 comes with its aura (192 of 192): the core's timing is right.
- Void Eruption, Venomfang Burst and Acidbrood Scourge strike round the struck target, up to 10, 8 and 6 yd: the core's radius, centre and targets are right. They also strike
  creatures nobody fights, in 0.1 to 0.6 percent of the strikes (`readers/log_procs.py`).

## Causes

1. `Spell::EffectResurrect` gave the health of the mana effect: 20 percent. In xh one burst of Cryo Surge took all of it, 0.06 s after the member stood up; nothing was announced
   when it accepted.
2. `BotRotationMgr::HoldsResurrection` did not ask what lies over the corpse. In xa the area of Poison Spear Volley 1247030 was known to the party and 0.45 s from its strike.
3. Every waking strike in i1903vu came from a blow that deals damage (`readers/proc_cause.py`), so the rule that a spell must deal damage stops none of them; that rule (bbb340c4808) was already in
   its build. xb: a tick of Blood Plague 55078 on a creature that trailed the tank by 30 yd. xf: Earthquake 298765 on a Starvation Effigy. xh: Venomfang Burst on a trailing creature.
   - The puller's wait for its trail (`BotTrailWait`) asked for 3 s of one creature's run within the strikes' reach. A run past a patrol, which walks too, is mostly shorter
     (`tables/trail_sim.txt`).
   - The gate of area spells looked 2 s ahead of the patrol, also for an area that lasts, and only at creatures of the planned pack: no Effigy.

## Changes

- `SpellEffects.cpp`: a resurrection in combat restores the health of its second effect.
- `BotBattleResRules.h`, `BotRotationMgrResourceOrders.cpp`: a dead member of any role stays down while an announced strike or a member's circle lies over it (25 s at most), and on lasting harmful
  ground 5 s at most. The row `Combat.death.resurrection_waited` names it (`over` 1 strike, 2 ground; `over_spell`).
- `BotTrailWait.h`, `BotWayRules.h`, `BotPullApproachOrders.cpp`: a run of 1 s past a creature on a patrol counts; 3 s past one that stands, as before.
- `BotAreaReach.h`, `BotDungeonMgrMoveGate.cpp`, `BotRotationMgrDsl.cpp`: an area that lasts looks at the patrol's walk for its time (8 s at most), at every creature the party fights.

## Results

Both sets: no server stall in 16 keys each; the bots were not compared with their logged players (`--no-verify`).

| check | result |
|---|---|
| patrol 11000565 woken in the second gather | 0 of 16 keys (i1903vn 1 of 14, i1903vu 3 of 14), `tables/gather.txt` |
| damage in the gather, the party's own, per second | median 2.03M beside 2.05M of i1903vn (-1 percent); first 75 s 169M beside 170M, `tables/gather_dps.txt` |
| strikes of the three procs per key, seconds 80 to 240 | 353, 307 and 271 beside 330, 282 and 244 of i1903vn |
| members that died within 3 s of standing up | 0 of 2, `tables/raises.txt` |
| health as they stood up | 60 and 69 percent in the first sample; i1903vu mostly 20 |
| waits | 1.1 and 3.4 s, beside the logs' median of 2.02 s from cast to first sign of life |

## Not proved

- The hold for an announced strike and for ground never answered in play: both raises had nothing over them (`over` 0). It is covered by the unit test of the rule alone; `OverCorpse`, which reads the
  hazards, is not tested. No member could be dead at the start: `.die` and `.damage` are refused on the console and a stage file cannot leave a member dead. The 16 parties before the stairs and the ridge
  (`raise.stage`) had 2 deaths in 420 s, one of them raised, and none was hit by Poison Spear Volley 1247030.
- 0 of 16 beside 4 of 28 in the two older sets together: with their rate, 16 keys without a wake come about in one of twelve sets by chance.
- Cryo Surge that picks a member after it stood up is not held; at 60 percent one burst of 181728 no longer takes all its health.
- Open: creatures on the tank ran some 20 yd away from it toward the patrol's walk at (4160,-5120) while they faced it (xh Territorial Matriarch and Keen-Eyed Strikers at 114 to 120 s, pg Spirit of Hunger at 119 to
  122 s, pn Curious Yearling at 143 s). The mesh has straight ways there (`nav-links`). The cause is not found; in xh and pg the wake followed from it, and no wait of the puller helps against it.

## Checks

Unit tests: 823702 assertions in 1869 cases passed (`tables/tests.txt`). `tidy gate --base 60e66865aa7`: exit 0. SQL check: `tables/sql-check.txt`.
