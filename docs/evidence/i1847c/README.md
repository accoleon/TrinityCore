# i1847c: The Twin Fangs (3421) Noxious Slick: the raid leaves the showered corner inward

Slice i1847c from slice/i1847b 24b97619b1. Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/` (the i1847a/i1847b scripts
`submerge_window.py`, `abilities.py`, `slick_entries.py` are used as they are).

## Where the after8 slick ticks come from

`positions-after8-retail.txt` (`scripts/retail_pos.py` on i1847b's `positions.json`, `scripts/our_pos.py`,
`scripts/tickorigin.py`):

- Retail raid finder players stand in at the submerge (162-165 s: median x 660.8, 9 of 223 at x >= 680) and step inward
  in the ring window (165-168.3 s: median 654.7, 2 of 224 at x >= 680), then walk on to x ~587 by 177 s.
- after8 bots: 162-165 s median 675.3 (27 of 125 at x >= 680); in the ring window they move out to the tip (median 673.1,
  45 of 125 at x >= 680).
- 57 of after8's 79 slick ticks (damage > 0, 168.3-200 s) are taken by the 45 bots standing at x >= 680 at the landing:
  they are behind the slick field and cross it after the emergence (Vile Flood detour `round`, slick escape `ring`).
  The 49 bots at 650-665 take 6.
- Why they go to the tip (`scripts/tiptrace.py`, after8 pull 4): at 165.0 s a bot at (676, -2) inside a forming ring gets
  12-23 safe spots of 169; the nearest open ground is the tip (688, 8), 12 yd away; inward spots past the field lie
  beyond the escape's 21 yd rings, and the toward-group lean (group centre ~ (670, 0), on the field) cannot keep it.
- The 165.0 s `1309471` damage rows are zero-damage `miss` rows of the forming (applied and taken back at once): the
  forming deals no damage.

## Change (build 652b5bc2f8)

- `BotHazard::NotePendingImpactToward`: a pending impact carries the point the fight leaves it toward (`Hazard::HasToward`).
- `UpdateCombatHazardAvoidance`: an announced impact candidate with a toward point sets the escape's toward point
  (`EscapeQuery::TowardImpact`), before the group-centre lean.
- `ChooseEscapeSpot`: with `TowardImpact`, a spot no nearer to the toward point than the bot ranks after every spot that is
  (5000, above the cross-another-shape 1000), and the rings round the bot reach out to `TOWARD_IMPACT_RING_YD` 33 yd.
- `boss_twin_fangs::ShowSlickRings`: each Submerge impact is announced toward `FloodCentre` (the platform's centre: the
  twins rise at the next corner and in the centre hole).
- Unit test: `Escape chooser: an announced impact's toward point takes the bot through the field toward it ...`.

## after9 (`twin-fangs-lower-gear.stage` --suffix ka-ke, 5 concurrent pulls, fresh stack)

`after9/submerge-window.txt`, `after9/slick-entries.txt`, `after9/positions.txt`, `after9/encounter-N-ref.*`,
`abilities-lower-gear.txt`.

| measure (5 pulls) | after8 | after9 | retail |
|---|---|---|---|
| Submerge+Slick per raid member, median (worst) | 21058 (40419) | 12945 (33250) | 6903 |
| per pull | 10986, 21058, 30687, 40419, 7143 | 12945, 13714, 33250, 12489, 8578 | 0-20190 |
| ratio to retail median (Done-when 0.75-1.33) | 3.05 | 1.88 | - |
| bots at x >= 680, 165-168.3 s | 45 of 125 | 15 of 125 | 2 of 224 |
| median x, 165-168.3 s | 673.1 | 658.4 | 654.7 |
| slick ticks from bots at x >= 680 at the landing / all | 57 / 79 | 21 / 54 | - |
| `no_spot` / `least_bad` / `cross` rows 160-200 s, per pull | 7,6,63,83,35 / 1,7,0,19,3 / 11,6,5,3,3 | 6,3,3,0,9 / 17,16,19,7,33 / 20,5,7,5,1 | - |
| Noxious Slick 1309471 (k/s, ours only) | 1.75 (0.59-3.28) | 1.06 (0.73-3.09) | - |
| Submerge deaths | 0 | 0 | - |
| deaths | 0 | 2 | - |
| kill median | 305.8 s | 303.3 s | - |

- Deaths: both Eternal Venom 1303196 stack-cap bursts outside the submerge window: Varvothkd (pull 4, 239.7 s, 11 stacks:
  Venomous Emergence then Corrosive Spit x2 at 238.8-239.5 s), Liagletoxkc (pull 5, 280.0 s, 13 stacks: two Caustic Globule
  contacts at 279.6-280.0 s). The toward point lives 165.0-168.3 s only (the pending impacts are erased at the landing).
- No ability is worse beyond after8's pull spread (`abilities-lower-gear.txt`): Eternal Venom 1303196 2.67 -> 3.63 (after8
  1.04-6.72), Eternal Venom 1290480 1.12 -> 1.26 (after8 1.02-1.28).
- Remaining ticks (pull 3, `scripts/stays.py`-style trace): after the emergence, the Vile Flood arc escape and the
  `front_detour` `round`/`end_out_of_ground` walks still take bots standing in the field (x 650-676) through slick discs
  (13 of pull 3's ticks from bots at 650-665); two tanks of pull 3 hold a `cleave` stand at the tip (687.5, -3.2) through the
  landing.
