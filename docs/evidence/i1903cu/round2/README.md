# i1903cx: slice i1903cu round 2, the stand lane past the chain's end, Rotten Ground, the Spirit of Hunger (item 1903)

Branch `slice/i1903cu`, final tip faa09e66966 (on bots 2c7dd28f540). Staging: `../i1903ct/den-key24.stage` /
`../i1903ct/den-key2.stage`, fresh suffixes, no GM command. Final waves: run 21, wave A `ia-ih,ik` (+24) + `ij` (+2),
wave B `ja-jh,jk` (+24) + `jj` (+2) staged 7 min later, 34 min to the snapshot. Probes on earlier commits: `probe-run15`
(94b96032716+, cut at 13 min), `probe-run17` (5c139f95c12, before the Rotten Supplies target), `probe-run19` (09f70b27897,
before the healer reach). Readers: `extra.py` (here), `../i1903cq/stand.py`, `../i1903cq/kills.py`, `../i1903co/route.py`,
`../i1903cu/gates.py`, `mplus-compare survival|kicks --ref Rq8vjW6TXLaMwYPA#1 --ours DB:21 --party ...`.

## What held the stand lane

`BotDungeonMgr::ChainEnd` sets `Chain.StandKind = None` when the walk's order closes (the pack collapsed, 5-8 s into the
stand). `Stand()`, `AtGatherStand()` returned at once on `StandKind == None`, so after the collapse the lane stopped
(the round 1 `gates.txt`: "lane not run in the last 0.6 s: 432" of 598 rows), and with it the summoner priority and the
stand's kick reach; the `hazard` gate was the Rotten Ground escape of `UpdateCombatHazardAvoidance` and the pile stepper
(`BotTankOrders::GroundStepper`) moving the tank instead. The lane now keys on `Chain.StandAtMs` (set only for a chain
with a stand, cleared when the next chain begins). Final waves: lane not run in the last 0.6 s 0 of 878 rows; no `hazard` gate.

## Ground (Rotten Ground 1297701)

- The lane steps the tank out of a lasting ground area itself (`StandGround`, `StandTakesGround`): the spot out of every
  area at 2.5-9 yd nearest the stack point (the origin when none), the pack in front, run speed sideways or forward and
  4.5 yd/s backwards; with none, the spot in the fewest areas. The escape takes no claim for such ground while the lane
  holds the tank (row `stand_ground`); the pile stepper yields in the lane's window.
- Rotten Supplies 1297699 now targets a random player other than the top threat (`target_type` 6): in 12 stored runs
  the tanks took 6 of 547 hits.

| tank, stand -3..+29 s | reference | i1903ct waves 1/2/3 | probe 17 | wave A | wave B |
|---|---|---|---|---|---|
| Rotten Ground /s | 0 | 11.3k / 20.8k / 8.3k | 20.0k | 7.6k | 11.7k |
| Rotten Supplies /s | 0 | 19.8k / 17.8k / 16.9k | 17.7k | 2.0k | 0.7k |
| stand rows in ground (+0..+30 s) | - | - | 8% | 6% (14 s pooled) | 9% (25 s pooled) |
| hazard escape claims / lane ground steps | - | - | 1 / 26 | 6 / 45 | 6 / 51 |

## Starvation Effigy timer (SmartAI, world migration 2026_12_20_25)

Reference (24 stored runs, 33 Spirit pulls; `wcl-ref events --ability 1238760,1238687,<taunts>` and melee): the first
begincast 3.4-4.3 s after a taunt on the Spirit (every pull with a taunt first; 4.2 s in Rq8vjW6TXLaMwYPA#1, Provoke 28.8 s,
summon at 34.5 s), at most 4.3 s after the first melee hit; one Spirit's repeat 24.3-26.6 s (median 25.5). Feast of Misery
follows the first Effigy by 3.6-5.2 s. The earlier "10 s after the Provoke" was stand-relative. Set: Effigy 3500-4500 /
24000-27000, Feast 7500-8500 / 24000-27000. Ours now: first begincast after aggro median 3.9 s (waves A and B, n 67),
repeat 26.0 / 25.7 s.

## Stand table (+24 parties; i1903ct = `../i1903ct/wave*/route.txt`)

| | reference | i1903ct w1 / w2 / w3 | wave A | wave B |
|---|---|---|---|---|
| tank yd/s at the stand | 2.14 | - | 1.75 | 1.42 |
| forward / strafe / back % | - / 51 / 44 | - | 5 / 42 / 46 | 3 / 48 / 47 |
| s to 90% within 8 yd | 8.8 | - | 9.1 (8/9) | 10.5 (9/10) |
| spread +4 / +8 s | 5.45 / 4.51 | - | 6.0 / 2.9 | 5.6 / 3.3 |
| lane gate (+0..+25 s) | - | - | stepping 180, gap 149, tight 37 | stepping 212, gap 189, tight 48 |
| parties without a stand | - | 0/9, 1/9, 2/9 | 1/10 | 0/10 |
| tank alive +15/+30/+60 | alive | 9/9 7/9 0/9; 8/8 7/8 0/8; 7/7 7/7 0/7 | 9/9 9/9 1/9 | 10/10 10/10 4/10 |
| members alive +15/+30/+60 (mean) | 5 | 5.00/3.89/0; 4.12/3.00/0; 4.71/4.57/0 | 3.89/2.11/0.56 | 4.50/3.70/1.40 |
| kills by +15/+30 s (median) | pack dying +30..+40 | - | 0 / 2 | 0 / 3.5 |
| route pull 10 reached | - | 1/9, 0/9, 9/9 | 10/10 | 10/10 |
| healer to tank (+0..+30 s median) | 9.6 | - | 11.0 | 11.4 |
| tagger first within 10 yd of the tank | at the stand | - | -0.2 s (8/9) | +0.5 s (10/10) |
| Earthwhisper Tender interrupted share | 1.00 | 0.71 (round 1) | 0.66 | 0.86 |

route.py counts the +2 party (ij, jj) in its "+24" pool; probe 19 (before the healer reach): healer 17.0 yd, no stand
3/20, tank alive +30 17/17.

## Effigies and the Spirit of Hunger

- First Effigy: summoned -12..-1 s before the stand, 15-45 yd out, at 99-100% health 25-37 s later: it ranks after the
  Spirit while beyond 8 yd of the tank (`StandCleaveYards`). Second Effigy: +15..+26 s, 2.6-10.8 yd, seen 5-11 s
  (reference: +7 s, 6.7 yd, dead by +19 s, about 12 s after it appears).
- Spirit distance median +0/+4/+8/+12 s: 36/37/5.8/4.5 yd (A), 44/41/13/4.6 yd (B); reference 2-6 yd. Beyond 8 yd it is
  channelling Feast of Misery or walking (gates.txt).
- Focus orders at the stand: Spirit 27 / Effigy 20 (A), 68 / 25 (B); round 1 Spirit 8 against Effigy 1633 over the run.
  `stand_focus` rows show the ranking per party.
- Spirit dead: only the +2 parties (17.3, 21.3 s after the stand); no +24 party kills it (reference: dead about stand +31 s,
  33 s from melee contact; median 43.5 s over 34 pulls).
- Feast of Misery 1238725 (reference 12 runs: every channel runs its 5 s, debuff p25 5.0 s; no interrupt or stun; the
  Spirit is never dead before its first Feast): party damage per channel median 2.1M (A) / 3.4M (B) against 5.4M per
  channel at +24 in Rq8vjW6TXLaMwYPA#1.

## Open

- The +24 parties still die between stand +30 and +60 s (tank alive +60 1/9, 4/10), kills by +30 s 2-3.5 against the
  reference's pack dying +30..+40 s.
- The first Effigy, summoned on the draw, stays alive far from the stack; the Spirit stands 36-44 yd out for the stand's
  first 6 s (its Feast channel).
- Probe 17's 5 of 18 +24 parties without a stand died on the walk back after the `stop tank_health` row (tank damage in the
  gather comparable to i1903ct); the final waves had 1 of 19.
