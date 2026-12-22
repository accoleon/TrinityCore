# i1903gn: one priority enemy a stand (Den of Nalorakk, map 2825)

Offline. No party ran on this code: every number about our future play is a projection. References: the six stored keystones at +20 to +25
(11 Spirits of Hunger 245855). Ours: party run 1 of i1903ea, run 50 (`RAW-WINDOWS.md`), 32 stands with a Spirit, 22 of them replayed
(those whose Spirit died within 125 s, so the wipes are left out).

## What the references do

| | references | ours |
|---|---|---|
| Spirit's life | 28-85 s | 66-198 s at +24 |
| single-target casts on the Spirit while it is in reach | Arms 89, Outlaw 79, Feral 76, Brewmaster 69 percent | Arms holds a guard order on Earthwhisper Tender 241814 |
| on a Starvation Effigy 245567 beside a Spirit | Arms 19, Outlaw 40, Feral 36 percent of the casts on the two | every dealer, at each summon |
| Effigy's life, median | 8.3 s; of 24, 15 finished one cast, none a second | 7.5 s |

`spirit_ref.txt`, `prio_ref.txt`, `guards.txt`. "They hardly turn to the Effigy" holds for the first Spirit of report 26582959 and for Arms;
in its second Spirit Outlaw, Feral and Brewmaster do turn, for 4 to 7 s.
The reference Arms' "18 Mortal Strikes a minute" are about 3 cast by hand: Unhinged adds five to each Bladestorm, logged as casts.

## Wrong targets

1. `PlanTargetOrders` gave guard orders before anything else, so Arms struck a Tender until it died.
2. A kill-first creature in the stack ranked first for every dealer, so all turned at each summon.

## Wrong rows

Arms, Outlaw and Brewmaster: none. They cast more often at 10 and more enemies in the references (Arms about 47 against 39 a minute without the triggered
casts, Feral 59 / 48, Outlaw 66.5 / 48.4, Brewmaster 53 / 50), with the same share of each ability: idle time, not covered here.
Feral, at exactly two enemies: Shred 33 percent of the casts against our 6, Swipe 16 / 38, Primal Wrath 5 / 17, bites 27 / 20 (three Ferals: +24, +17, +7;
`feral_rows.txt`). From three on Swipe is right: 31 percent against 16 of Shred, 115-139k a cast against 45-61k.
Rake, 16 percent of theirs and up to 42 of ours at ten and more, is worth more a cast than Swipe there; it is left as it is.

## The change

- `BotPriorityEnemy.h`: the damage a second of an enemy (`bot_gather_incoming`) over a member's health, plus a cost of the fight's length by its health,
  plus a cost for a caster; five times its own cost and once each enemy within 8 yd. Kept until another is worth 1.5 times it.
- `PlanTargetOrders` gives it to every free dealer, in a keystone of bots only and wherever a summoner fights; not while gathering.
- A kill-first creature in the stack gets the fewest dealers that have it dead before its second cast, given before the guards.
- Guards: none for a caster within 5 yd of the priority enemy, at most half the dealers otherwise (i1903gm: five Effigies stood beside parties whose
  dealers were on guard orders).
- `103_feral.dsl`: at exactly two enemies in a keystone Shred, Rip on the target, Primal Wrath only while both lack Rip.

Left out: a walk rule charging each walker its own share (i1903gm's second point). `WorthWalk` charges the whole party's walk, and also counts the whole
party's strikes, and all dealers go together. The tried rule sends as many or fewer dealers at every distance (`walk_rules.txt`): it would leave more Effigies.

## Fit (`fit_priority.txt`)

Constants chosen on every second gather, judged on the rest. Fresh choices (last target dead) hit the reference's target 0.502 / 0.527; most maximum
health 0.395 / 0.473, chance 0.17 (n 233 / 203: the gain on the judging half is within what chance can give). With the last target kept: 0.80 / 0.81 of all casts, but 88.5 percent of
the casts name the last target anyway, so that figure says little.

## Replay (`replay.txt`: tuning half / judging half, 11 stands each)

| rule | Spirit s | casts finished | Effigies with a second | Feasts | on the Spirit k/s | damage M | stand s |
|---|---|---|---|---|---|---|---|
| recorded | 68.5 / 77.3 | 2.55 / 3.00 | 0.27 / 0.18 | 2.82 / 3.18 | 474 / 459 | 150 / 144 | 70.7 / 83.9 |
| built | 57.4 / 65.2 | 3.00 / 2.91 | 0.18 / 0.09 | 2.55 / 2.73 | 662 / 657 | 149 / 142 | 65.2 / 74.1 |
| every dealer to the Effigy | 61.5 / 68.8 | 1.09 / 0.73 | 0.09 / 0.09 | 2.55 / 2.82 | 600 / 607 | 150 / 142 | 68.5 / 76.8 |

Total damage is the enemies' health, so it is equal but for overkill; it does not show a gain or a loss. The 34 s after the Spirit's first hit: 2453 -> 2496 and 2206 -> 2246 k/s.
Sending every dealer to the Effigy costs the members slightly less health (566 against 580 on the judging half); the built rule follows the task's.
Not in the replay: the limit on guards, the Feral rows, members' deaths, and that dealers walk.
Targets alone do not reach the reference's 34 s.

## The first gather with the Spirit from the start (`first_gather.txt`, six +24 keys, median, seconds after the gather is hit)

| | Spirit dead | last creature dead |
|---|---|---|
| recorded | 121.5 | 123.0 |
| priority enemy | 109.5 | 116.5 |
| priority enemy, Spirit from the start | 101.5 | 114.0 |

2.5 s of the stand, at the price of a Spirit's Feasts and Effigies during the opening. Survival is not modelled.

## To read in a later party run (+24)

| | now | expected |
|---|---|---|
| single-target casts on the Spirit while it is in reach, Arms / Outlaw / Feral | guard and Effigy orders first | above 70 percent |
| Spirit's life, stands without a wipe | 68-77 s | 57-65 s |
| Effigies beside the party that finish a second cast | 0.2-0.3 a stand | not more |
| Feral at two enemies: Shred / Swipe / Primal Wrath, share of casts | 6 / 38 / 17 percent | about 33 / 16 / 5 |
| casts a minute at 10 and more enemies | Arms 39, Feral 48, Outlaw 48, Brewmaster 50 | unchanged |
| **Tender casts finished** (1241214, 1297696) | 6 percent guarded with a member within 5 yd, 30 percent unguarded | the risk of the guard change: near 30 percent it is to be taken back |

`priority_enemy` rows (Group / controller) name each choice. `checks.txt`: the check list at cbb5b95dd68.
