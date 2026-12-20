# i1903bl: kick needs from the casts, kick order, stop deferral, orb waves (item 1903)

Base: slice/i1903bk ef6b178312e (bots d24c830dc9c + i1903bk). Staging: `../i1903ai/den-key2.stage` (+2) and
`../i1903bk/den-key5.stage` (+5), two copies each per round (`--suffix`), four concurrent organic keystone runs from the first
pull through The Hoardmonger; five rounds, one build each (round N's build is the commit before its evidence commit).
Raw windows: `RAW-WINDOWS.md`.

## Reference read (`ref_kicks.py` -> `ref-kicks.txt`, `ref_orb_waves.py` -> `ref-orb-waves.txt`)

- **The retail 0.66 / 0.84 / 0.52 were "not went off" shares, not kick shares**: `ref_intervals.py` (i1903bh) counts
  begun - went off, which holds casts cut by the caster's death. Split by the Interrupts events, +2..+5 (four runs):

  | cast | begun | went off | interrupted | cut otherwise | interrupted / begun | not went off |
  |---|---|---|---|---|---|---|
  | Earth Bolt 1241214 | 79 | 27 | 30 | 22 | 0.38 | 0.66 |
  | Healing Breeze 1297696 | 25 | 4 | 14 | 7 | 0.56 | 0.84 |
  | Insatiable Hunger 1238801 | 33 | 16 | **0** | 17 | **0.00** | 0.52 |

  +24 (the staged party's report): Earth Bolt 0.82 interrupted, Healing Breeze 0.69, Insatiable Hunger 0.
- **Retail never kicks Insatiable Hunger** (0 of 41 begun over five runs): it is a 6 s cast (SpellCastTimes 171) every 6 s,
  and the Starvation Effigy dies mid-cast. With two casts open, retail kicks Earth Bolt or Healing Breeze while Insatiable
  Hunger is open (7 + 4 times), Healing Breeze over Earth Bolt (1), never the reverse.
- **Who kicks** (+24, same composition as ours): Brewmaster tank 13, Outlaw 11, Arms 11, Feral 9, Restoration healer 3;
  +2..+5: the tank kicks most in three of four runs, the healer 0-2.
- **Orb waves** (+9 DrWQRX8f2Hktv76Y#23): Cosmic Ascension begincasts at offsets 0 0 1 1 2 2 3 3 4 4 s in all 11 waves; all
  ten orbs' Unstable Power removed at one moment 4-7 s in (9 of 11 waves), so one area answer covers the whole wave.

## Changes

1. `AddOpenCastKickNeeds` (BotRotationMgrKick.cpp): every interruptible cast or channel open on a creature in combat with a
   member (its PvE combat references), within 40 yd of the anchor, that no timeline entry or affix need names, is a kick need;
   danger `OpenCastKickDanger` (BotRotationMgrTimelineBuild.cpp): heal 2, control or a hurting channel 3, damage 4, the rest 5
   (Insatiable Hunger: 5, `other`, below Earth Bolt as retail). Event `Group.controller.kick_open_need`.
2. Kick order (`PlanKicks`, BotKickPlanner.cpp): of the kickers in range, a non-healer before the healer, then the shortest
   interrupt reach (a melee kick takes a cast in melee, the 30 yd Wind Shear stays for the far casters), then rank.
3. Stop deferral (`PlanStopOrders`): a stop on a cast a kicker of the party can still take (its interrupt back before the cast's
   last window) waits for its own last window (cast + hold delay + 350 ms + 900 ms); affix casts wait until the first covered
   orb is 2 s from the stop's last moment, so the area stop covers the wave.
4. Orbs (XalatathBargain.cpp): the wave's ten spots are laid round the fighter when the bargain completes and filled two a
   second over 4 s; the ring is 7 yd (one Incapacitating Roar removes a retail wave).
5. Reach for affix casts: a melee kicker steps in up to 25 yd to an orb and an area stop on orbs walks up to 25 yd (both timed
   against the cast's end); a stop that must face its target turns to it (Storm Bolt stops were refused UNIT_NOT_INFRONT).
6. Telemetry `Combat.timeline.enemy_cast_begin` (Spell::prepare, dungeon creatures' cast-bar casts): begun casts for the
   like-for-like share; `kick_unassigned` `out_of_reach(N)` carries the distance.

## Check (`slice_kicks.py` -> `kicks-stops-roundN.txt`, `orbs.check` -> `check-roundN.txt`, `encounter-rN-*.txt|json`)

Per cast, first pull through The Hoardmonger, rounds 1-5 pooled (`pooled-rounds1-5.txt`; the trash kick logic is the same in
all five builds; begun = `enemy_cast_begin`), against the retail +2..+5 split above:

| cast | key | begun | kicked / begun (retail interrupted) | kicked+stopped / begun | not went off (retail) |
|---|---|---|---|---|---|
| Earth Bolt 1241214 | +2 | 226 | 0.49 (0.38) | 0.62 | 0.63 (0.66) |
| Earth Bolt 1241214 | +5 | 264 | 0.48 (0.38) | 0.61 | 0.62 (0.66) |
| Healing Breeze 1297696 | +2 | 51 | 0.53 (0.56) | 0.55 | 0.59 (0.84) |
| Healing Breeze 1297696 | +5 | 57 | 0.44 (0.56) | 0.53 | 0.56 (0.84) |
| Insatiable Hunger 1238801 | +2 | 50 | 0.00 (0.00) | 0.00 | 0.86 (0.52) |
| Insatiable Hunger 1238801 | +5 | 49 | 0.00 (0.00) | 0.00 | 0.90 (0.52) |

i1903bk on the same measure (begun without the casts cut by death): Earth Bolt 0.52-0.59 kicked+stopped, Healing Breeze 0.50-0.58.
The uncovered trash casts are out of every interrupt's reach: `kick_unassigned` round 2 (`unassigned-reach-round2.txt`):
median 29-46 yd from each member to the Earthwhisper Tender (Wind Shear reaches 30 yd, the melee step in 10 yd).

Orbs of Ascendance (+5, `check-roundN.txt`: whole runs; `kicks-stops-roundN.txt`: Hoardmonger window):

| round | build | orbs | destroyed / finished (whole runs) | stopped share in window | Gift x3+ lines |
|---|---|---|---|---|---|
| i1903bk | 10 at once, 10 yd ring | 90 | 88 / 2 | 0.98 | 0 |
| 1 | two a second, ring follows the fighter, stops immediate on orbs | 100 | 85 / 15 | 0.88 | 5 |
| 2 | + affix stop window | 100 | 89 / 11 | 0.89 | 3 |
| 3 | + ring laid at the cast (10 yd) | 90 | 65 / 25 | 0.76 | 12 |
| 4 | + 7 yd ring | 90 | 77 / 13 (11 in one party) | 0.86 | 7 |
| 5 | + 25 yd affix step-in and stop walk, stop facing | 100 | 94 / 5 (all in one party) | 0.95 (retail +9 0.99) | 1 |

Round 5 area stops covered 4-6 orbs each; `orbs.check` 3/5 (failures 5 <= 4, one Gift x3 line).

The Hoardmonger: 20 kills in 20 pulls, 0 deaths in every pull (BotEncounterReport closes); round 5: +2 35.0 / 33.3 s, +5 40.6 /
43.7 s (i1903bk +2 33.2 / 37.0 s, +5 42.0 / 41.3 s).

Who kicks the trash (interrupted Earth Bolt / Healing Breeze / Scavenge, all four copies): round 2 Feral 22, Arms 19, Restoration
16, Brewmaster 15, Outlaw 11; i1903bk Brewmaster 23, Feral 21, Restoration 19, Arms 10, Outlaw 9; retail +24 Brewmaster 13,
Outlaw 11, Arms 11, Feral 9, Restoration 3. The healer's share fell from 0.23 to 0.19; its kicks left are the casts only Wind
Shear (30 yd) reaches.

## Still open

- Healing Breeze not-went-off 0.56-0.59 vs retail 0.84 and Earth Bolt kicked above retail's interrupt share: the uncovered casts
  are Earthwhisper Tenders 30-45 yd from the party; retail closes that by the party's position against caster packs (line of
  sight pulls, melee on the casters), which is the pull/position lane, not the kick planner.
- Insatiable Hunger: a kick need now (danger 5) but never kicked, as retail; our Effigies die mid-cast more often (0.86-0.90 not
  went off vs 0.52), the kill-first order.
- Orbs: the ring is laid round the bargain's fighter (`FindFighter`: the first player in combat); in one party it lay 27-36 yd
  from the tank, and that party let 5 orbs finish in round 5. Retail's ring centre is not in the logs (no orb positions).
- Rotation spells still refused UNIT_NOT_INFRONT while moving (Pummel, Rip, Rake: round 5 13 lines); the stop lane's Storm Bolt
  refusals fell from 38 to 11 with the stop facing.
- Not run: the tests/game BotKickPlanner cases (the slice has no test build route); `Kicker`/`Reach` gained fields at the end
  (default 0/false keeps the rank order the cases check).
