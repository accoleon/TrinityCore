# i1903lx: seconds in which a damage dealer presses nothing

Base a4f425a9e16. Ours: the parties of i1903ks and i1903ky (Arms, Elemental, Subtlety; Outlaw, Feral). Logs: eight +24 runs (26968381
first). Idle = time in combat beyond the global cooldown with no cast. No party ran on this build: the corrections are shown by
unit tests and a boot, not by a run. M = idle seconds times the dealer's own damage a second.

## Idle share, percent of the time in combat (ours / logs)

| | gathers | other trash | Hoardmonger | Sentinel | Nalorakk | casts a minute, gathers |
|---|---|---|---|---|---|---|
| Arms | 16.5 / 11.9 | 19.3 / 15.1 | 9.7 / 3.3 | 8.6 / 2.2 | 17.1 / 4.1 | 43.9 / 55.0 |
| Outlaw | 20.9 / 15.5 | 23.5 / 17.3 | 16.0 / 6.7 | 10.8 / 6.9 | 11.9 / 8.2 | 51.4 / 64.7 |
| Feral | 23.9 / 17.3 | 26.4 / 18.5 | 18.0 / 9.4 | 20.6 / 13.1 | 19.2 / 13.4 | 47.5 / 49.7 |
| Elemental | 15.4 / 18.2 | 14.5 / 16.6 | 10.6 / 7.1 | | | 49.5 / 45.9 |
| Subtlety | 62.7 / 19.9 | 61.3 / 28.3 | 49.1 / 19.9 | | | 24.3 / 48.2 |

Every cause per dealer and section: `tables/causes.txt`. The log's Arms casts count triggered Mortal Strikes. Subtlety waits for energy:
the archive predates its class correction (efee4accab9), so it is left out of the sums below.

## Where the trash seconds above the logs' go (`tables/excess-by-phase.txt`)

| phase | ours idle / logs | M above the logs | share |
|---|---|---|---|
| the shelter from Harsh Winds | Arms 41 / 12, Outlaw 47 / 14, Feral 63 / 15 | 511 | 40 % |
| the tank draws a gather | 85 to 94 / 56 to 68 | 336 | 26 % |
| the rest of the fight, Arms, Feral, Outlaw | 14 / 12, 18 / 15, 16 / 14 | 440 | 34 % |

Elemental is 169 M under the logs in the last row; the shares leave that out. The logs' wind is not read apart: its row takes their fight's
share. The draw is the first contact to the stand; pulls that are no chain are in the last row, in ours and in the logs.

The rest, idle M in all (not above the logs), gathers and other trash together: walks round Rotten Ground 171, the kick escort 186, way orders 154,
boons 98, the tagger's walk 89, Pulverize 69, no target 168, standing without a named cause 230. The bosses are 171 M above the logs, the Hoardmonger 119 of them:
unnamed walks 36, soak walks 52, chases 29, Bonespike Slam 20, standing 34. These are named, not corrected.

## Causes and corrections

1. **The tank stayed out of the shelter.** The stand lane was asked before the shelter place: with the lane running the tank was in the shelter at 1
   of 38 wind starts, without it at 39 of 57 (`tables/tank-at-wind.txt`, i1903ky). The lane now yields (`BotPullApproachOrders::Stand`), and the shelter comes before the step
   out of ground areas (`TankHoldsSpotLocked`).
2. **Melee members stood on their ring place out of reach.** In 112 of 184 winds a member with a victim, in the tank's shelter, had fewer than three swings in 9 s. They now take the point
   inside the rim, out of ground areas, from which the target is in reach (`BotShelterPlan::StrikeSpot`); none: the ring place as before.
3. **Dealers held everything the tank drew until the stand.** In the logs 97 % of their hits in a draw (4764 of 4915) are on creatures the tank had struck,
   the first about 1.5 s after its first. A dealer now strikes such a creature within its reach of the wait point, and its area spells may hit it
   (`BotStandOpener::StrikesWhileDrawn`). The healer still waits; creatures the tank has not struck are still left alone.
4. **A reflected spell's damage** goes to the member who reflected it, in `Combat.damage.done` (`reflected: true`) and in the encounter
   report. It does not enter the member's own damage rate. Periodic damage of a reflected aura is not covered.

**Earthquake is not corrected**: 49 carries, 18 M of idle time, 0.6 % of the trash loss. The logs carry only its strikes (1247366, 1247367), not the mark, so how far the
players carry it was not measured. Draws longer than the logs' (10.5 s for 7.9, Arms) come from the route and stay.

## Checks

`tables/unit-tests.txt`: 13 cases, 722 assertions, `[botstandopener],[botshelter]`. No rotation row changed, so the rotation tests were not run. Boot: a0b8aee08f36.

## What shows each one in the next party run

| correction | event | before |
|---|---|---|
| 1 | `Dungeon.shelter.hold` of the tank `sheltered: true` while the stand lane runs | 1 of 38 |
| 2 | members with a victim and three or more `damage.done` of kind melee in the wind's first 9 s | 72 of 184 |
| 3 | `target.assist` attack, aided `chain_gather`, before `pull.chain` result `stand`; idle in the draw | 85 to 94 % |
| 3, the risk | dealers' deaths and `target.threat_hold` in the draw | |
| 4 | `damage.done` with `reflected: true` at Nanea | none |
