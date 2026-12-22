# i1903hr: merge round C (Den of Nalorakk, map 2825, Mythic+)

Base `slice/i1903hf` (4326d098ecb). One merge commit each, in this order: `slice/i1903hi` (438cbeec3d7), `hj` (f71ba1025e9), `hh` (bdadaafff63),
`hk` (8a6e184e0ce), `hl` (4b385246486), `hn` (4b33c20add2). Not here: `hg` (comes with `ho`), `ho`, `hp`.

## The merges

| merge | file | settled |
|---|---|---|
| hi | rotation SQL | ours, regenerated after all merges (`compile_dsl.py --migration`) |
| hj | `BotDungeonMgr.h`, `BotDungeonMgrMoveGate.cpp`, `BotRotationMgrDsl.cpp` | `AreaOpenAllowed` takes `margin` and `walkYd`, see below |
| hj | `BotHazardEscape.cpp` (test) | both sides' cases |
| hh | `264_restoration.dsl`, rotation SQL | both sides' conditions on both totem rows |
| hk | `BotAIEncounterWalk.cpp`, `BotPullApproach.{h,cpp}` | both sides; `BotPullApproach::Joined` is the one definition of the joined disks |
| hk | shelter part | left out (`View::Packs`, `CLEAR_LATE_MS`, `no_pack`, the pack order, its test) for hg's rule; `EntersNow` stays; `BotWayOrders::Taken` removed (no caller) |
| hl, hn | none | merged without conflicts |

## Decisions more than one branch changes

| decision | one side | the other | merged rule |
|---|---|---|---|
| how far an area spell is tested (`AreaOpenAllowed`) | hi: a margin of 1 yd for an area that strikes at once, else 5; cones spare what stands behind | hj: a walk of 15 yd for an area that moves with its caster, counted for a melee party member only round its victim or the tank | the margin replaces the fixed one everywhere, the walk is added to the reach only, a moving area always has 5 yd, the search covers both |
| Healing Rain's Acid Rain in that test | hk: radius 7.5 yd, against the 5 yd margin | hi: the margin depends on the spell | unchanged in effect: a spell with no enemy area of its own keeps 5 yd |
| when a Restoration totem waits | hf: a gather's draw, unless a member is at half health | hh: a party-wide hit 1.2 to 6 s ahead | both |
| Feral at 5 combo points, and in Bear Form | hi: Rip or Shred when every finisher is refused | hh: nothing but the hold until the bellow lands | both; hh's `noop` row stands above hi's rows |
| who soaks | hf: a whole-party circle takes everyone | hh: a damage dealer costs one stack more in the choice | both, no contact |
| refusing a leap or charge | hf: it meets a wandering creature | hk: it would wake an unpulled one | both; the tank is no member of the way lane, so hn's Roll rules are untouched |
| escape spots | hj: a damage dealer stays in reach of the pack | hn: the tank walks through small ground on its gather walk; hf: no spot without a way back | disjoint (hj excludes the tank); all apply |
| who moves a member (`MoveOwnerRank`) | hk: `Way` 7, above tank swap, boon errand (6), kick, the stands (4), assist, run and follow | hh, he: throw stand and cone stand under `Stand` (4); hf: floor jump and gate errand under `Run` (2) | `Way` wins, rightly: the others are walks that could wake a creature. Hazard (8), cover and the mechanics stay above it. The floor jump waits while the lane holds (15 s at most); its teleport does not ask |
| throw stand against cone stand | hh `UpdateThrowStand` | he `UpdateConeBossStand` | same rank; the throw stand is tested first and ends the tick |
| a gate errand under way | hl: cancelled when the straight way to the spawn wakes a creature, turned back for a draw | hk: the lane leads the member round that creature towards a stored point | **written here**, below |
| the puller's gather with a tagger | hn: a moved stand keeps the guide's tags | hf and earlier: the chain ends when the puller has nothing left to draw | **written here**, below |
| the tagger | hk: exempt from the way lane once away from the wait point | hn: its walk uses speed abilities; hl: a tagger is busy for errands while the gather runs | all; at the wait point the tagger is a member like the others |
| the tank's way at the key's start | hn: walks 44 yd towards the Ethereal Pyre in the countdown, members cross with it | hl: no errand across a link | no contact |

## Written here

- `Gate errands and the way lane`: the lane stores the errand's spawn (`BotGateOrders::ErrandOf`) and lets the walk go when it changes; a
  member the lane walks is not tested for "the straight way wakes a creature" (`BotWayOrders::Leads`). Without the first the lane kept
  walking a turned-back member to its spawn (`ReleaseMove(Run)` does nothing while `Way` owns); without the second the test cancels the
  errand the lane is leading round.
- `Gather plan`: with no creature left for the puller, the tags are dropped. hn's own waves (b07ffa287, 152880063) hold 296 chains begun
  again within 1 s on 6 tanks, up to 127 s: the chain ends as it begins, which stops the tagger. hf, hk and hl waves hold none.

No server run has produced either case on this build.

## Checks (`checks.txt`)

Build, boot (`Missing name` 0, FATAL 0, ASSERT 0), 748603 assertions in 698 cases, `dslcheck.py`, `--check-engine`, `--verify-migrations`,
the four rotation tree tests, `bot-state-teardown` 0 findings, `bot-event-log-schema` ok, `wow-sql-migration check` ok. One new SQL number
against `hf`, `2026_12_21_28`. Slice `bots.conf`: the five `Bot.Dungeon.*` keys of `i1903hf` added (first boot: 5 `Missing name`).

## Smoke waves: two +24 parties, bound 11 (`den-key24.stage`, `wave.py`, `wave1.txt`, `wave2.txt`)

From the key's start to 30 s after the second stand. Wave 1 ran the six merges and the errand fix, wave 2 also the gather plan fix.

| | ra | rb | sa | sb |
|---|---|---|---|---|
| first gather: stand, s | 14.5 | 16.0 | 14.9 | 13.9 |
| tags planned / first cast, s | 5 / 12.7 | 5 / 13.4 | 5 / 13.2 | 5 / 13.2 |
| tank health lost in the 5 s after the turn back, percent | 9 | 8 | 2 | 7 |
| last tank Roll of the draw, yd of walk left | 47 | 34 | 67 | 78 |
| deaths | 0 | 0 | 0 | 0 |

- No crash. No movement owner held for over 15 s. No pull or damage in the countdown. No hazard claim of the tank between `begin` and `stand`.
- `Group.way.round`: round 2, clear 3, walks_on 2, back 3, hold 2, moved 1 over the four parties; no `gave_up`. `Group.floor.leave`: no row.
  `Group.pull.open_refused`: two rows in ra (healer 188443, tank 121253), one in sa (healer 188443), none in rb and sb.
- **`Tiger's Lust` was not cast in the draw or on the walk back**: the stand follows the turn back within 1.7 s, so the tank's speed after
  the turn back is not measured.
- One tag cast in each first gather but rb, then `tag_late`.
- **The Berry Bush 244941 was used by no party, and no `Group.gate.errand` or `turned_back` row exists.** At the key's start the puller's
  order goes to the bush (`gate.pick`), as in hl, and is cancelled as the gather is decided; `gate.called` reads `waits` at 8 s, 0.3 s
  after `begin` (the projection puts the called creature on the drawing tank). By the stand the way over the bush is longer than the
  40 yd an errand may add. `BotGatherCapacity::FitsCalled` lets the called creature join at the stand (wave 3).
- rb, second gather (102.6 to 103.5 s): 5 chains ended and begun again within 1 s on `stop` `tank_health` (under 45 percent), then the draw
  ran. That path is older than these branches.
- Two parties a wave: no comparison of damage, deaths or times.

## Wave 3: the called creature joins at the stand (72c694970cb), four +24 parties (`gate.py`, `wave3-gate.txt`, `wave3.txt`)

`den-key24.stage` with `--suffix ta..td`, `Bot.Dungeon.GatherMaxCreatures = 11` in the slice's `bots.conf` for the wave.

**The projection took 4 creatures for the first gather in all four parties (`reason` `capacity`, 7 creatures: survival 15.5 s), against
9 in waves 1 and 2 (`gather_max`).** So the wave does not run the fix in the case it was made for, a draw of 9 (the draw is 5 s, not
8 s more), and its tank health, damage and times do not compare with waves 1 and 2. Inferred: the slice's learned
`bot_gather_incoming` rows, which waves 1 to 3 write to, changed between wave 2's decision and this one.

| | ta | tb | tc | td |
|---|---|---|---|---|
| `gate.called` | fits, one row at 0.2 s (arrive 30.4, survival -1) | same | same | same |
| errands: member, s after `begin`, detour yd | Feral 0.3, 38; Arms 4.3, 40 | none | Arms 0.5, 25; Feral 1.5, 25; Arms 3.5, 28 | Feral 0.2, 27; Arms 4.3, 30 |
| 244941 used, s after the key | 15.2 (Arms) | stolen by the Striker | 14.5 (Arms) | 15.2 (Arms) |
| user back within 8 yd of the tank, s | 22.7 | | 20.4 | 26.3 |
| user's lowest health until at the stand, percent | 80 | | 54 (Thornclaw melee) | 87 |
| first damage: Brewmaster / Outlaw / Resto / Feral / Arms, s | 11.6 / 13.1 / 16.3 / 17.9 / 20.9 | 11.7 / 13.0 / 14.4 / 21.6 / 13.6 | 11.9 / 13.3 / 13.3 / 24.4 / 19.5 | 11.7 / 13.0 / 13.2 / 22.1 / 19.0 |
| tank health lost in the 5 s after the turn back, percent | 0 | 38 | 0 | 0 |
| `turned_back`, `way.round` `errand`, chain begun again within 1 s | 0 | 0 | 0 | 0 |
| deaths to 30 s after the second stand | 0 | 0 | 0 | 1 (Feral, 70.6 s, Spirit of Hunger) |

- **tb, no errand**: its stand is moved 25 yd for the patrol 11000504 (`stand_patrol`) to (4334.7, -5020.5). The way over the bush then
  adds 44 to 46 yd for every member from 8.3 s on, over `GATE_ROUTE_DETOUR_YD` 40 (the `site.Clear` detour test and `ShareOut`'s bound).
  The other stands, moved 15 yd (ta) or not at all (tc, td), give 25 to 40 yd. Nothing changed for it: the rule holds as written.
- The Keen-Eyed Striker 245752 is not summoned by the use: spawn 11000596 perches above the bush and glides to it once a player is within
  60 yd (`npc_den_of_nalorakk_berry_striker`), casts Scavenge 1239394 from about 17 to 20 s and stays at the bush. It hit nobody and
  nobody hit it in any party. Where the bush was used by 15 s the cast took nothing; in tb it stole the offering (`Server.log`).
- The tagger is the Outlaw in every party, never an errand's member.
- The Feral's errand is withdrawn after 1.5 to 3.5 s with reason `busy` in ta, tc and td (an open boon order) and given to Arms; in tc
  Arms's first is withdrawn after 0.5 s with `stunned`. The Feral's first damage is late with and without an errand (tb 21.6 s).
- The errand costs its user about 6 s of damage at the pack: Arms' first damage 19.0 to 20.9 s, 13.6 s in tb.

## What the next party run must show

| from | observable | expected | take it back when |
|---|---|---|---|
| hi | Feral `pull.open_refused`, Rake and Swipe | no idle Feral at 5 combo points; two creatures struck by nearly every Rake; no Swipe at nobody | more `pull.area_hit` rows than the base (4, all Brewmaster 450763) |
| hi | Feral damage scaled to the creatures struck | about 1.0 of the reference at 6-7 | |
| hj | `open_refused` of 446035, first +24 gather | Bladestorm within 10 s of the stand, 2 or more in 40 s | |
| hj | `pull.area_hit` with 50622; `readers/mech.py` | none; Slam missing under 1%, upgrades .17-.22 a use, Slayer's Strike .65+ | the walk rule is too wide |
| hj | Arms damage on single bosses | compared with the reference's Heroic Strike count | |
| hh | Healing Stream and Stormstream Totem at The Hoardmonger's bellows | -1.2 to +2 s of the bellow, more healing in the 3 s after | |
| hh | bellows 6 and 7; Arms Mortal Strike a minute | an own defensive on every member that has one; against 19 a minute | |
| hk | `Group.way.round` | `round`, `trail`, `hold`, few `gave_up`; no member start of 11000518 or 11000565 with the member inside the radius; arrival after the tank 1.7 s median | |
| hl | `Group.gate.errand` before the first stand | 244941, detour under 40 yd, used by about 30 s | 245750, or `yd` over 100. Wave 3: 3 of 4 parties, used at 14.5-15.2 s, on a draw of 4 |
| hl | `Group.gate.turned_back`; first use to `gate.done` | rare; six uses soon after the last route pull | many; minutes |
| hl | first Spirit of Hunger | dead by 50 s, at most two Feasts | a third Feast |
| hn | the tank's `navlink.cross` hop | 4 s or less from the timer | a member pulls in the countdown |
| hn | gathers of 9 and more: `stand_plan` tags, casts | 5 tags, casts near 5 and 10 s of the draw | the Outlaw dies on the way, `tag_late` in most parties |
| hn | tank speed in the 5 s after the turn back, `Tiger's Lust` | 10 yd/s or more, pace `regroup` | swings from behind |
| hn | `avoid.hazard` claims of the tank between `begin` and `stand`; Roll on the last leg | none for Rotten Ground; none under 32 yd | 11000528 and 11000508 still join through the tank |
| hr | `pull.chain` `begin` twice within 1 s | none | any with tags planned |
| hr | a gate errand on a draw of 9 (`capacity` `chosen` 9 or more): `gate.called`, the errand, the use | given; the stand not moved over 15 yd for a patrol | `waits`, or a detour over 40 yd |
| hr | a gate errand with `way.round` rows of the same member | `result` `errand` or the use | the errand expires, or the member stands to 15 s |
