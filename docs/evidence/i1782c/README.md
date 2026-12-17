# i1782c: kicks to the planned kicker on The Lost Explorers, The Twin Fangs pull timeline

Slice i1782c, base `f48e71438a` (bots tip). Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/` (`plan_share.py`,
`bars.py`, `kicks.py` from i1782b; `kicker_trace.py` new; `plan_share.py` gains the `spent` class).

Staging (5 raids per side, concurrent): `docs/reference/wcl/3497-raid-finder-lost-explorers.stage`
(McpgXA4FQndCBKh8#1, band 90.4-112.9 s), `docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (vNkXcCVTYx2p8BZD#1,
band 160.2-200.3 s), `docs/reference/wcl/3470-raid-finder-nekzali.stage` (3 raids, after only), each with a fresh
`--suffix`. A wave is parked with its `park-*.stage` (`.bots logout`) before the next build.

## Sets

| set | build | Lost Explorers enc | Twin Fangs enc | Nek'zali enc |
|---|---|---|---|---|
| before | `f48e71438a` (bots tip) | 6-10 | 1-5 | - |
| after1 | `030db971cd` | (no Lost Explorers plan: a raid passing the twins planned them; fixed in `b23dd48229`) | 11-15 | - |
| after3 | `36fd440dd8` | 28-32 | 20-24 | 25-27 |
| after4 | `05f1c706b0` | 38-42 | 33-37 | - |
| after5 | `64fdd5266e` | 48-52 | 43-47 | - |
| after6 | `49818b68e7` | 61-65 | 56-60 | 53-55 |
| after7 | `a043c465df` | 77-80, 85 | 72-76 | 69-71 |
| after8 | `d7416e1db5` | 95-99 | 88, 90, 91, 93, 94 | 87, 89, 92 |
| after9 | `70cd9629e8` | not run (a stage line failed: `Bot 'Shatreltiamk' is already in a group`; parked) | 100, 102, 104, 105, 107 | 101, 103, 106 |
| final | `af05844949` (head) | 113-117 (suffixes qa-qe; after7's ma-me reused the before wave's Shatreltiama-e the same way) | 108, 109, 111 | 110, 112 |

The after9 failure: a two-letter suffix truncates `Shatreltiam` to `Shatreltia`, so `mk` named the one-letter-suffix
bot `Shatreltiamk` of an earlier wave, still online in its raid; `park-leftover.stage` logs the `Shatreltiam*` bots out
and the final wave uses `q*` suffixes, checked absent from `characters` before staging.

after2 was cut short and parked (encounters 18, 19 unused). Encounters 66-68, 81-84, 86 are raids of earlier waves that
walked on to the next boss or logged back in after a park (item 1830); none is measured.
`af05844949` removes the kick hold; the other kick changes are final from `49818b68e7`.

## The Lost Explorers 3497: Icebound Flames bars (`<set>/kicker-trace.txt`, `bars.txt`, `kicks.txt`)

`chained` = stopped by an interrupt-effect spell another bot aimed at another target (the Protection Paladin's
Avenger's Shield at Trader Gebbo bouncing to Scrollsage Iku: an own row of that bot with the same kick spell on another
target in the 150 ms before the landing). Each chained bar also reports whether the planned kicker's kick stayed unspent
(its order cancelled `other_interrupt`, none fired). A bar the party's timeline saw open with no order or kick is counted
from its `Combat.timeline` cast-bar rows (ended when it closed before its landing).

| set | bars | planned kicker | chained (planned kick unspent) | another | ended | completed | doubled | wasted | kick orders to the plan entry's kicker |
|---|---|---|---|---|---|---|---|---|---|
| before | 25 | 6 | 13 (13) | 3 | 2 | 1 | 0 | 1 | 22/25 |
| after3 | 26 | 16 | 4 (4) | 1 | 3 | 2 | 0 | 0 | 23/24 |
| after4 | 24 | 11 | 4 (4) | 2 | 4 | 3 | 0 | 0 | 24/26 |
| after5 | 26 | 20 | 0 | 5 | 1 | 0 | 0 | 4 | 24/29 |
| after6 | 25 | 23 | 2 (2) | 0 | 0 | 0 | 0 | 0 | 22/22 |
| after7 | 25 | 25 | 0 | 0 | 0 | 0 | 0 | 0 | 25/25 |
| after8 | 25 | 25 | 0 | 0 | 0 | 0 | 0 | 0 | 25/25 |
| final (`af05844949`) | 24 | 22 | 1 (1) | 0 | 1 | 0 | 0 | 0 | 22/22 |

after7 and after8 ran with the kick hold (`KickHeldByOther`, removed in `af05844949`: an Avenger's Shield bounce that
stops a bar is a valid interrupt). The final set is the code without it: 23 of 23 stoppable bars stopped, 22 by the
planned kicker and 1 by a chained interrupt (encounter 115 at 36.9 s, Gardrelvarqd's Avenger's Shield aimed at row
12597931, landed on Iku at row 12597940, no order yet issued for the bar, the planned kick unspent). Its ended bar
(encounter 115 at 110.5 s, timeline row 12799199) closed after 0.6 s as Trader Gebbo left Empowered; the boss log's
84.5 s cast of that raid opened no cast bar (its target, Feldridelxqd, was thrown up by a Bouncy Mushroom).

Causes, by the rows the trace names:
- before / i1782b after4: the Protection Paladin's damage-rotation Avenger's Shield 31935 at Trader Gebbo bounces to
  Scrollsage Iku and stops a bar ordered to another kicker (i1782b after4 rows 6929586-6929588; before: 13 bars). This
  is a valid interrupt: the board cancels the planned kicker's order (`other_interrupt`) and its kick stays unspent. The
  hold added in `030db971cd`/`a043c465df` is removed in `af05844949`; the trace counts these bars as `chained`.
- i1782b after4 enc 66 row 6925447: the planned Protection Paladin was knocked back by Mighty Thud (row 6925019) and the
  planner gave the bar to the in-range kicker. Fixed in `030db971cd`: the planner waits for the planned kicker while the
  cast leaves `PlannedWaitMs` (1500 ms), steps a planned melee kicker in, and a kicker a few yards out keeps its order.
- after3 enc 28/32 at 114 s, after4 enc 38 at 114 s (row 4438279 issued, 4452442 refused range): the Retribution
  Paladin took the order beside Gebbo, waited for its rank window (the last 550-800 ms), stepped out of Throw Junk
  (row 4445753) and was out of reach at the window. Fixed in `05f1c706b0` (a drifted melee kicker walks back in) and
  `64fdd5266e` (an ordered kicker kicks as soon as it reaches the cast).
- after5: the pull bar planned for the Shadow Priest Silence 15487 missed four times (`no_outcome`; order rows 5321061,
  5397655, 5428398, 5580796). Silence is an aura (SPELL_AURA_MOD_SILENCE, no interrupt effect) and Scrollsage Iku's
  CreatureImmunities -173 MechanicsMask 1234599678 has bit 9 (silence): it never stops Icebound Flames (0 landed in 9
  orders over the waves; it lands on Spirit Bolt). Fixed in `49818b68e7`: a kicker whose kick the caster is immune to is
  no candidate for the plan entry or the order (`KickStopsCaster`), and refuses an order on it as `immune`.

## The Twin Fangs 3421 (`<set>/encounter-N-ref.txt`, `plan-share-3421.txt`)

| set | kills (s) | in band | deaths | orders from a plan entry |
|---|---|---|---|---|
| before | 194.5, 196.1, 168.4, 177.6, 193.9 | 5/5 | 2 (Submerge 1308556 at 162.5 s) | no plan |
| after1 | 193.9, 166.7, 182.8, 164.0, 198.5 | 5/5 | 1 (Submerge) | 23.4 % (stand pair unmatched, fixed in `36fd440dd8`) |
| after3 | 194.3, 190.6, 187.1, 183.5, 173.8 | 5/5 | 3 (2 Submerge, 1 Eternal Venom) | 99.4 % |
| after4 | 194.2, 199.7, 201.0, 193.8, 209.2 | 3/5 | 4 (3 Submerge, 1 Eternal Venom) | 99.7 % |
| after5 | 189.2, 187.4, 193.6, 177.6, 186.2 | 5/5 | 0 | 99.8 % |
| after6 | 187.3, 200.3, 185.8, 207.7, 195.3 | 4/5 | 1 (Stone Breaker) | 99.6 % |
| after7 | 195.6, 186.2, 175.8, 193.5, 185.7 | 5/5 | 5 (Submerge) | 99.9 % |
| after8 | 168.9, 164.3, 203.4, 188.4, 172.8 | 4/5 | 1 (Submerge) | 99.8 % |
| after9 | 187.9, 182.4, 189.6, 190.1, 184.6 | 5/5 | 0 | 100 % |
| final (head) | 178.6, 188.4, 205.1 | 2/3 | 1 (Submerge) | 100 % (601/601) |

plan_same_bot per kind (pooled per set; `spent` = the entry's member had landed that kind in the 120 s before):

| set | external | group_cooldown | soak |
|---|---|---|---|
| after3 | 15/27 (spent 9, none 2) | 5/8 (refused 3) | 0/109 (none 109) |
| after4 | 15/24 (spent 5, none 3) | 3/8 (refused 4) | 0/112 (none 112) |
| after5 | 15/24 (spent 6) | 4/7 (refused 3) | 0/96 (none 96) |
| after6 | 17/31 (spent 12) | 5/6 (refused 1) | 0/113 (none 113) |
| after7 | 15/23 (spent 6) | 4/8 (dead 3) | 0/109 (none 109) |
| after8 | 19/30 (spent 5, none 5) | 1/2 (refused 1) | 0/112 (none 112) |
| after9 | 14/27 (spent 10, none 2) | 5/8 (refused 3, `busy`: Tranquility accepted, not fired in time) | 0/105 (none 105) |
| final | 10/15 (spent 3, busy 1, other 1) | 2/4 (busy 2) | 0/67 (none 67) |

Caustic Globule 1289993 is an areatrigger soak: planned as windows (the soak entries above), never assigned ahead
(`AssignSoaks` skips areatrigger rules), so `none`. Coiling Ichor 1290814 is planned as a spread window. No walk-out
rule exists for The Twin Fangs. Re-plans per pull: `phase:2` at the submerge (162.5 s), `phase:3` after it,
`spent:<healer>:external`, `death:<bot>`, `refusal:<healer>:group_cooldown:busy` (versions in `plan-share-3421.txt`).
Deaths: the Submerge impacts (1308556, Noxious Slick on the corner) at 162.5 s are the cause in every set, before included.

## Nek'zali 3470 (regression; i1782b: 140.0-153.8 s, 0 deaths, plan-entry share 99.7 %)

| set | kills (s) | deaths | orders from a plan entry |
|---|---|---|---|
| after3 | 145.0, 146.3, 143.9 | 0 | 224/228 (98.2 %) |
| after6 | 146.7, 143.5, 142.2 | 0 | 229/235 |
| after7 | 141.5, 138.3, 141.5 | 0 | 224/228 |
| after8 | 140.0, 138.4, 140.3 | 0 | 212/216 |
| after9 | 140.8, 143.4, 141.5 | 0 | 225/225 (100 %) |
| final (head) | 142.8, 144.5 | 0 | 151/151 (100 %) |

The unplanned rows before `70cd9629e8` are one Holy Paladin per raid whose stand order is `melee` (its combat posture)
while its plan entry is a healer's stand; `d7416e1db5` planned by the plan-time posture, which flipped to the other Holy
Paladin at the pull; `70cd9629e8` matches a melee stand order to a healer's planned stand.

## Unit tests

`unit-tests.txt`: `[botpullplan]` and the whole tests binary at the head.
