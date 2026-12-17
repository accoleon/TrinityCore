# i1847f: The Twin Fangs (3421) raid finder, the bots' Vile Flood response on the real beam

Slice i1847f from bots 19f6643549 (i1847e landed: Vile Flood casts, a 12 x 75 yd box turning 190 degrees in 14 s from
Vexhul at (611.5, -0.3)). Raw windows: `RAW-WINDOWS.md`. Unit tests: `unit-tests.txt`.

Staging: `docs/evidence/i1847a/twin-fangs-lower-gear.stage`, five suffixed copies composed into one file per wave
(`tools/stage-library/stage-library suffix <file> <xx>` per copy, then `stage-library compose`; `wave-ka.stage` is the
first; the others differ only in the suffix), staged with `./stack.sh stage i1847f <wave>`; the previous wave parked with a
file of `.bots logout <bot>` lines before the next build. One stack (fresh at `new`), worldserver restarted only by
`./dev-loop.sh --stack i1847f` between builds. Builds run one after the other because each needs its own binary.

## Sets

| set | build | waves (suffixes) | encounters |
|---|---|---|---|
| base | 19f6643549 (bots tip) | ka-ke, ma-me | 1-5, 11-15 (6-10: la-le, cut by a restart at 1:09-1:33, not measured) |
| B1 | 37b489d7a2: sweep escape | na-ne, oa-oe | 16-25 |
| B2 | 8b5ea150a5: B1 + hold near the sweep's edge, first form | pa-pe | 26-30 (the second wave was cut before the pull by the next build) |
| B3 | 743a6f0355: B1 + hold as the last resort + speed and dash spells | ua-uf, va-vf | 31-40 |
| B4 | 9f3854e77e: B3 + each bot its own spot offset | wa-wf, xa-xf, ya-yf | 41-55 (41-45 parked by mistake at 190-225 s: their 162.5-190 s window is whole, their fight is not; whole-fight tables use 46-55) |

## Change

- `BotHazard::NotePendingSweep` (BotHazardMgr): a beam that turns round its caster, with start bearing, turn direction,
  rate, whole turn, the box's half width and when it starts; a later note replaces it. The shared scan shows the part still
  to be swept as a front arc and the hazard carries the sweep fields.
- `boss_twin_fangs::NoteFloodSweep`: the script announces the sweep at the rise (starts in 4 s) and again at tick 0, in
  place of the cone of beam + turn left refreshed every 1.25 s.
- `BotHazard::SweepEscape`: behind the beam, past its end bearing or out of reach: stay. Ahead of it: the bot stays and
  fights until the beam reaches it within its walk out + 2 s (`SWEEP_LEAVE_SLACK_S`), then takes the shortest straight
  walk the turning beam does not catch (simulated yard by yard; no torrent before the 4 s cast ends): behind the start
  edge, past the end bearing at its distance or nearer the caster, or out of reach. With none at run speed, the same walks
  at 1.6 times its speed (`RunSpeedClear` false), else across to behind it or out of reach. The box keeps its width at
  every distance (`BeamHalfWidthYd`).
- `BotAI::UpdateCombatHazardAvoidance`: a sweep hazard takes the `SweepEscape` spot (spots out of ground areas and reached
  without crossing one first). A bot that escaped holds its spot near the sweep's edge (`NearEdge`: within 0.5 rad behind
  the trailing edge, past the end bearing, within 8 yd past the reach) when no other hazard moves it (B2 held it before
  every other hazard: bots stood in Noxious Slick and Sanguine Storm). Each bot offsets its spots by its own step (B4:
  0.07 rad and 3 yd steps, five by guid).
- `BotAI::UseWalkAbility` (the movement abilities a hazard escape, soak or stack walk spends; `WalkAbilities[]`): urgent
  rows for a sweep the bot outruns only faster than its run speed: Divine Steed, Sprint, Tiger Dash, Dash, Aspect of the
  Cheetah, Death's Advance, Hover, Fel Rush, Chi Torpedo, Roll, Gust of Wind; on an urgent walk the existing rows (Shimmer,
  Blink, Ghost Wolf, Angelic Feather, Power Word: Shield with Body and Soul) are used from 4 yd whatever the victim's reach.
- `bot_boss_event_cast` regenerated (the script's lines moved).

Not ported from hold/i1847d: `wait_out_of_impact` (the baseline's front_detour waits held no bot in a storm glob: largest
glob 4 victims), the inward Submerge ranking and the cleave stand dropped while submerged (the pack's place at the landing
is set before any Vile Flood row and varies most between pulls of one build: `slick-vs-pack.txt`).

## Measures (162.5-190 s window per raid member unless named; `window-abilities.txt`, `<set>/submerge-window.txt`, `<set>/flood-window.txt`)

| measure | base | B1 | B2 (5) | B3 | B4 (15 / 10 whole) | retail |
|---|---|---|---|---|---|---|
| Submerge+Slick median (worst) | 13105 (19623) | 4360 (21330) | 3970 (59419) | 11695 (43695) | 6164 (36848) | 6903 (0-20190) |
| ratio to retail median | 1.90 | 0.63 | 0.58 | 1.69 | 0.89 | - |
| Submerge deaths | 0 | 0 | 0 | 0 | 0 | - |
| Vile Flood median (worst) | 23542 (175268) | 49389 (91999) | 81170 (257880) | 9943 (53057) | 52027 (119532) | 132651 |
| players hit per sweep (1294605 victims), median | 4.5 | 5.5 | 4 | 1 | 4 | 9.5 (2-17) |
| Sanguine Storm 1306876 median | 28098 | 52581 | 56930 | 48035 | 24254 | - |
| Sanguine Storm vs reference (whole fight, `abilities.txt`) | 2.38 | 4.35 | 4.75 | 4.04 | 2.15 | - |
| storm victims per impact (max) | 1.44 (4) | 2.07 (10) | 2.46 (11) | 1.79 (5) | 1.47 (4) | - |
| Noxious Slick vs reference (whole fight) | 1.11 | 0.61 | 2.92 | 1.10 | 0.90 | - |
| Eternal Venom 1303196 vs reference | 3.32 | 3.29 | 3.32 | 2.70 | 3.57 | - |
| deaths, whole fight | 1 / 10 | 1 / 10 | 0 / 5 | 5 / 10 | 3 / 10 | - |
| kill median | 295.5 s | 302.0 s | 299.5 s | 302.4 s | 302.0 s | - |

Per pull (Submerge+Slick per raid member): base 0, 19623, 1657, 16463, 13331, 1657, 14132, 12112, 16936, 12879; B1 11983, 0,
0, 1657, 4105, 21330, 4241, 4478, 10076, 7637; B3 8661, 7661, 1408, 43695, 13136, 8917, 23925, 20310, 23022, 10254; B4 36848,
13757, 5861, 19466, 13257, 0, 4642, 5114, 12029, 12278, 23454, 6164, 4477, 5028, 3145.

Deaths (all outside the 162.5-190 s window except base's):
- base: Shadaflelmme 175.7 s Eternal Venom 1303196 (Vile Flood pull, 175 k per raid member).
- B1: Sashegelnne 299.5 s Stone Breaker 1310371.
- B3: Vlunouuf 292.5 s Stone Breaker; Varvothuf 316.4 s Eternal Venom; Telfloseluc 299.5 s Stone Breaker; Vlunouva 207.6 s
  Eternal Venom; Kiazothovd 253.4 s Eternal Venom.
- B4 (46-55): Liagletoxxb 299.5 s Stone Breaker; Kiazothoxc 268.0 s Toxic Fumes 1294976; Beteixxf 238.9 s Eternal Venom.

Speed and dash spells (`sweep-places-and-speed.txt`): B4 had 14 ahead bots and 51 caught bots whose walk the beam
catches at run speed; `encounter move_ability why=sweep_outrun` cast ok 8 times (Dash 2, Ghost Wolf 2, Divine Steed 1,
Roll 1, Shimmer 1) and refused 9 landings (Blink, Shimmer, Roll, Gust of Wind: `landing_hazard`). Retail casts them about
3 times as often in the flood window as elsewhere; ours are too few to move a measure.

## Findings

- The baseline's slick damage after the landing is mostly the Vile Flood escape: the tip pack (Vexhul's tank at the
  corner, the flood's start bearing) leaves the whole announced sweep at the rise for ring spots inward (585, -15) through
  the formed slick field (`base/tick-actions.txt`: pull 2, 11 ticks on bots that left the cleave stand at (684, 3) on a
  `front_arc` escape at 168.6 s). The sweep escape sends them a few yards sideways behind the start edge or out of reach
  instead. Split by the bot's last row (`slick-by-cause.txt`), the flood-escape slick falls 6832 -> 3043 (B1) mean per
  raid member.
- B1 raised Sanguine Storm (one glob on 10 bots in pull 17): 26 of the 27 caught bots had already escaped ahead at the
  rise and were walked back onto the start line by their own walks (the melee chase behind Vexhul, `take_spot_behind`)
  before the torrent started, then all crossed to one spot behind the start edge. The hold near the edge (last resort,
  B3) and the per-bot spot offset (B4) answer it: B4 storm victims per impact 1.47, max 4, as the baseline's.
- The pack's place at the landing (168.3 s, before any Vile Flood row) differs between pulls of one build: bots at x >= 665
  base 65 of 250, B1 19 of 250, B3 80 of 250, B4 73 of 375 (`<set>/pack-at.txt`); B3's Submerge+Slick (11695) is set mostly by escapes out of the
  formed field (`slick-by-cause.txt` slick_escape 7655 mean), not by the flood.
- Deaths outside the window are more frequent on the sweep builds: Eternal Venom 1303196 after 200 s (B3 3, B4 1) and
  Stone Breaker 1310371 at 292-299.5 s (B1 1, B3 2, B4 1); the baseline had 1 in 10 pulls, B4 3 in 10. Vile Flood's torrent
  applies Eternal Venom and the sweep builds take more of it (B4 median 52027 against 23542, still below retail's 132651);
  that the extra stacks cause these deaths is a hypothesis this run did not test (no per-death stack trace was read).
