# i1903cu: the first +24 stand's compaction, the Spirit of Hunger, the Tenders, the tagger (item 1903)

Base: slice/i1903cq (stand lane), rebased onto bots after the waves (i1903ct on it). Staging: i1903co's `den-key24.stage` /
`den-key2.stage`, fresh suffixes, no GM command. Before = i1903cq run 13 wave 5 (`../i1903cq/run13/stand-wave5.txt`).
Waves: run 8 on build 8851b008d57, wave 1 `pa-pi` + `pj` (+2), wave 2 `qa-qi` + `qj` (+2) 6 min later, 26 min.
Readers: `../i1903cq/stand.py`, `../i1903cq/kills.py`, `../i1903co/route.py`, `gates.py` (the lane's gate per stand row),
`mplus-compare kicks --window gather:1`. Outputs: `stand-wave1.txt`, `stand-wave2.txt`, `kills-wave*.txt`, `route.txt`,
`gates.txt`, `kicks-gather1.txt`.

## What held the compaction steps (gap 1)

Not Spinning Crane Kick: `cast_holds` (IsMovementPreventedByCasting) was 0 on 322729 rows (run 3). The gate field showed:
1. every step was replaced on the next tick (`step_cut` rows: motion 5 after 50-330 ms): the step claimed nothing, then
   claimed as `Run`, which ranks under the engage chase (Assist) and the facing hold's restored chase; OpenOn and
   chain_gather (Run) chase too. Fix: the step claims as the posture's `Stand` and the run's chases leave a step in flight.
   Run 8: 87 steps, 9 cut (run 4: cuts = steps).
2. the lane stopped ~8 s into the stand (lane_age grew to 16 s): Execute ends with the walk order and the posture's
   `StandOwns` was not reached. Fix: the controller ticks the lane every 100 ms of the stand.
3. now the largest gate is a live `hazard` claim (394 of 598 rows +0..+25 s): the Rotten Ground escape of
   UpdateCombatHazardAvoidance re-claims the tank every tick while Thornclaw Gatherers drop ground at the stand.

## First stand, +24 parties

| | reference | before (cq wave 5) | wave 1 | wave 2 |
|---|---|---|---|---|
| tank yd/s at the stand | 2.14 | 0.56 | 0.89 | 1.84 |
| forward / strafe / back % | - / 51 / 44 | 22 / 40 / 30 | 24 / 39 / 33 | 26 / 17 / 47 |
| s to 90% within 8 yd | 8.8 | 10.2 | 10.9 (4/5) | 7.7 (5/7) |
| spread +4 / +8 s | 5.45 / 4.51 | 6.9 / 3.3 | 7.0 / 2.5 | 5.9 / 3.1 |
| parties reaching the stand | - | 9/9 | 5/9 | 7/9 |
| tank alive +15 / +30 / +60 | alive | 9/9, 8/9, 1/9 | 5/5, 4/5, 0/5 | 6/7, 4/7, 0/7 |
| members alive +15/+30/+60 (mean) | 5 | 4.67 / 3.33 / 0.56 | 5 / 3 / 0 | 3.71 / 2.57 / 0 |
| kills by +15 / +30 s (median) | pack dying +30..+40 | 0 / 2 | 0 / 4 | 0 / 4 |
| route pull 10 reached | - | 4/9 | 9/9 (top 10-11) | 9/9 (top 10-11) |

The 2/9 and 4/9 parties without a stand died on the walk back: the summoner-last leg order (Spirit of Hunger drawn just
before the stand's own pack, 55-75 yd out) made that walk the longest with the full pack on the tank; it is dropped.

## Starvation Effigy, Spirit of Hunger, Earthwhisper Tender

- Effigy: first one still summoned in the walk (-10..-2 s, 25-33 yd from the tank) in 6 of 12 parties: the Spirit casts
  1238760 where it stands 2-5 s after its draw (SmartAI first timer 500-3500 ms + 1.5 s cast); the reference's Effigy
  appears 10 s after the Spirit's Provoke. Drawing it last does not move the summon; the open lever is the Spirit's first
  Effigy timer or drawing it at the stand. Second Effigy +15..+25 s, 0.7-11 yd, alive 6-15 s. Effigy casts per party in
  gather 1: begun 4.08, completed 3.08 (before 7.18 / 5.88; reference 2 / 1).
- Spirit of Hunger beyond 8 yd (`gates.py`): still channelling Feast of Misery 1238687 132 rows, moving 130, still casting
  1238760 28, still with nothing 26, CanNotReachTarget never set: it stands for its 1.5 s cast + 5 s channel (channel
  interrupt flags hold movement); no creature movement defect. Distance +2/+6/+10/+14 s: 52.7/36.0/8.1/2.1 (wave 1),
  42.8/34.3/7.8/4.1 (wave 2); reference 2-6.
- Spirit as the stand's priority target: 8 target orders in run 8 (the Effigy 1633); no +24 party killed it before wiping.
- Tender: interrupted share 0.71 (before 0.69, reference 1.00); distance 3.2-7.7 yd wave 1, 3.6-12.8 wave 2.
