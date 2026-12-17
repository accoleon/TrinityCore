# i1778i: Essence Rend dispels held at the cast, bearer kept at its drop (raid finder Nek'zali 3470)

Stage `docs/reference/wcl/3470-raid-finder-nekzali.stage`, two waves of five raids (`--suffix` pb-pe, pf-pj; the
unsuffixed raid is the stack's boot raid), finder wing 3316 from the entrance; pull 1 is the boot raid interrupted by
the dev-loop restart and is excluded. After = slice/i1778i 9111a26fed87. Before = i1778h's archive (bots tip + a90c3624e3).
Raw: `RAW-WINDOWS.md`. Scripts: `scripts/rend_dispels.py` (per dispel: bearer distance from the well (205.8, -0.2) at the
cast, nearest non-bearer, time since applied, 3 s release, tank bearers' distance over the debuff, burst 1292899 hits),
`../i1778h/scripts/dispel_pulls.py` (pull table). Outputs: `after-rend-dispels.txt`, `before-rend-dispels.txt`,
`after-pulls.txt`. Unit tests: `unit-tests.txt` (whole suite 3296 assertions / 208 cases, `[botdispel]` 141 / 11, pass).

## Causes (from i1778h rows 150246-160830, tank Thaedrelxba, app 6)
* The tank's carried walk-out reached its drop (166.2, -10.8, 40 yd from the well) and stopped 1.58 yd short (arrival 1.5
  yd, a dead leg). From 4.9 s on it moved back toward Nek'zali (167.7 to 175.4 in 0.7 s) with no `carried_area` steer:
  `BotAI::MoveOwnerRefuses` lets the engage chases (Assist `start_attack`, Kick, FaceHold) replace a Hazard owner's move,
  and the carried walk holds the feet as the Hazard owner. Nothing in the walk-out stayed the tank.
* That dispel (cast 8.03 s, 7631 ms after landing) was a 3 s release by design: that Rend's duration was 9750 ms
  (`Combat.dispel.applied duration_ms`), so 2119 ms were left, and `BotEncounter::DispelHeld` releases at 3000 ms or less.
  The re-review read the aura as 15 s. The walk-back was the real defect; the burst of that bearer landed at 33.8 yd.
* `RunDispelOrders` / `AssignedDispel` did not re-check `DispelHeld` at the cast (only the planner at the issue).

## Change
* `DispelOrderRefusal` and `AssignedDispel` (BotRotationMgrDispelOrders.cpp): the order is refused with the new reason
  `held` (`BotOrder::Reason::Held`, like Range / LineOfSight) and the rotation's assigned-dispel row gets no target while a
  `BotEncounter::DispelHeld` aura of the spell's types is on the target; the planner re-plans (the held application
  gets no need until it releases). The rotation's own dispel rows already test `DispelHeld` in `FindDispelTarget` /
  the dispellable list, evaluated at each cast.
* `BotAI::CarriedKeepsFeet` + `MoveOwnerRefuses(..., carriedHold)`: while a bearer of an encounter's carried aura
  (rule with `dispel_min`) holds a drop spot and the aura is on it, the Hazard owner refuses Kick / Assist / FaceHold.
  The tank stays at its drop until the dispel lands or the debuff ends; the boss is left to follow its threat.

## Result (10 pulls: pa-pj minus the interrupted boot raid, 10/10 kills)

| | before (i1778h, 5 pulls) | after (10 pulls) |
|---|---|---|
| Rend dispels | 19 | 40 (4 per pull) |
| distance from well at cast, median / min | 40.3 / 31.3 | 40.9 / 40.0 |
| nearest non-bearer, median / min | 12.0 / 6.3 | 13.8 / 8.6 |
| released by 3 s left | 2 | 0 |
| dispels failing 40 yd / 8 yd without the release | 1 (Getelsithba 39.97 yd) | 0 |
| burst 1292899 hits on non-bearers | 1 | 0 |
| time to dispel median / worst (ref 4.33 s) | 2874 / 12717 ms | 3172 / 8574 ms |
| doubled, orders without outcome | 0, 0 | 0, 0 |
| lowest tank health per pull | median 88.1 | median 88.0 (min 75.6) |
| deaths | 0 | 0 |
| kills, s | 5/5, 140.9-149.8 | 10/10, 134.4-162.9, median 140.6 |

Tank bearers (6 dispelled): they walk 14-21 yd out of the well to 40.0-47.9 yd and the last distance equals the
maximum, none walked back (before: Thaedrelxba 40.1 max, 33.8 at the dispel). The Hazard owner refused 104 engage
chases in 20 rows (`Movement.owner.refused owner hazard`). The `held` refusal of a dispel order never fired in these 40
dispels: no dispeller got an order for a bearer whose hold re-engaged, as the bearers stayed put; it is covered by the
unit case on the reason only.
