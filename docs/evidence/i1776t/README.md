# i1776t - why a walking Restless Amani goes with no tactic order on raid finder Nek'zali, before and after the one order board

Question: on slice/i1776 (one `BotOrder::Board` for kick, tactic, group cooldown and external orders) a walking Restless
Amani (261509) went long stretches with no tactic order (i1776 B-after i10, B-after2 i12). Is the one-board refactor the
cause, through the new cross-kind busy rule or otherwise?

## Observation
`Group.controller.tactic_gap` (framework row, written by `PlanTacticOrders` after the pass's orders are committed): for
every Amani in the planner's snapshot with no stun or root on it and no open tactic order naming it, once it has been
free for 1 s, one row per add per 2 s with `free_ms`, `eta_ms`, `dr_stun`, `dr_root`, `slow_ms`, `displaced`, the verbs
the planner tries on it now (`verbs`) and per agent of the raid the test that kept it from the link it came closest to
(`agents[].why`: dead, cannot_act, role, busy_own, busy_other_kind, no_ability, displace_hold, cooldown with
`cooldown_ms` past the fire time, out_of_reach, missed_recently, spell_dead, retry_hold, none). The reasons come from
`BotTacticPlan::Evaluate`, which `PlanTactics` itself now calls per agent (the planner's lambdas moved into it, no
behaviour change), and `BotTacticPlan::ExplainGap`. A live floor Amani the snapshot leaves out (no walk: its Gravebound
Advance broke and it fights) gets a row with `in_snapshot` 0; the analysis counts those apart.

Unit tests (`unit-tests.txt`): `[bottacticgap]` 3 cases (every reason, the verbs tried, the closest verdict, and the
planner orders an add exactly when the gap names an agent with reason none); whole suite 98 cases / 1329 assertions
after, 91 / 1272 before (the before branch has no board tests).

## Method
Same observation commit on both sides, one slice, one after the other, same data and conf (`configs/bots.d/bots.conf` as
i1776 README B: `Bot.Raid.Enabled=1`, `Bot.Raid.PartiesPerWing=5`, `Bot.Dungeon.QueueWithoutPlayer=0`,
`Bot.Dungeon.DungeonId=0`, `Bot.Debug.CombatMetrics=1`, `Bot.Debug.SpellHits=1`, `Bot.Stage.SkipFinderItemLevel=1`).
- after: `slice/i1776` + `5d6552e5d7` (binary `5d6552e5d780`), stage `B-after-obs.stage` (suffixes ta-te).
- before: `i1776-before-obs` = `fbeb8dbbb7` + `e932a6b848` (binary `e932a6b8481c`), stage `B-before-obs.stage`
  (suffixes sa-se).
Both stage files are `i1748a/nekzali.stage` x5 through `i1748i/scripts/multi_suffix.py`. The previous side's bots were
logged out first (`logout-before3.stage` for ya-ye, `logout-after-obs.stage` for ta-te). Scripts:
`i1748f/scripts/amani_control.py` (`B-*-obs/amani-control.*`), `scripts/gap_analysis.py` (`B-*-obs/gaps.*`),
`scripts/gap_detail.py` (`B-*-obs/gap-detail.txt`).

## Results (5 raid finder groups per side, 5/5 kills each)

| | before | after |
|---|---|---|
| Amani on the floor / reached the well | 72 / 0 | 66 / 0 |
| covered rise->end (amani_control) | 0.842 | 0.845 |
| tactic orders issued (per Amani on the floor) | 266 (3.69) | 220 (3.33) |
| gap rows / gaps | 282 / 104 | 265 / 103 |
| gap seconds total / per Amani on the floor | 524.5 / 7.28 | 477.8 / 7.24 |
| gaps > 8 s (seconds in them) | 17 (205.7) | 18 (199.6) |
| standing Amani rows (in_snapshot 0) | 74 | 30 |

Reason mix, every agent verdict over every gap row (role and no_ability are the agents with no ability of a verb tried):

| reason | before | after |
|---|---|---|
| out_of_reach | 1739 | 1723 |
| cooldown | 1729 | 1667 |
| busy_own | 219 | 180 |
| displace_hold | 6 | 19 |
| missed_recently | 3 | 0 |
| busy_other_kind | 0 (no such rule) | **0** |
| retry_hold, spell_dead, cannot_act, dead, none | 0 | 0 |
| role / no_ability | 1410 / 1944 | 1325 / 1711 |

Gaps over 8 s: before out_of_reach 473, cooldown 447, busy_own 40, missed_recently 1; after cooldown 521,
out_of_reach 508, busy_own 46. The closest verdict of each gap row (what the Amani waited on): before out_of_reach 277,
missed_recently 3, displace_hold 2; after out_of_reach 264, displace_hold 1. No reason appears only after.

## Cause
Not the refactor: busy_other_kind is 0 in all 265 after rows, the reason mix and the gap time per Amani match the base
(7.28 vs 7.24 s; 17 vs 18 gaps over 8 s), and neither side had a well in these 10 pulls (the 2/10 of i1776 stays a
chance result: 2/15 after vs 0/20 before over both runs).

The gaps are the tactic planner's own, on the base too (`gap-detail.txt`):
1. **Reach.** The planner orders only an agent whose ability reaches the add from where it stands now (a `Reach` row:
   range, line of sight, knockback direction, grip target). Every gap row has 6.2 (before) / 6.5 (after) agents with a
   ready ability out of reach - Death Grip (Flodim), the knockbacks (Zelkakorth, Thaethars), Hammer of Justice of the
   Retribution paladins (Shellorr, Hizeis, Muvlell, Beltranus), Storm Bolt of the warriors (Zeithaeth, Horbroum,
   Lelkrael) - and nothing moves a ready stunner toward a walking Amani, so the add walks until one comes within reach.
2. **Cooldowns.** The six Beast Mastery hunters' Intimidation (60 s) is the stun in reach; in the gap rows it is down
   (cooldown verdicts of every bot: median 43 s left), spent on the wave's first links.
3. **Verbs left.** 249/282 (before) and 226/265 (after) gap rows are on a slowed Amani: the root rule's not-slowed
   condition and the slow's own lead drop root and slow, leaving stun, grip and knockback; 68 / 54 rows have the stun
   diminished (`dr_stun` 2), leaving grip and knockback.

Example (after, instance 35, Amani 0x149, 19.6 s free, 19.8% health, 6.1 s from the well, slowed 17.2 s, verbs
stun,grip,knockback): 11 stunners on cooldown 7.3-30.2 s, Shellorrte (Hammer of Justice), Flodimte (Death Grip),
Zelkakorthte and Thaetharste (knockbacks) out of reach.

The pre-existing cause - no agent with a ready stun is brought within reach of a walking Amani, and the planner only
picks among those already in reach - is its own item; it is not fixed here.

## Files
`B-before-obs/`, `B-after-obs/`: `amani-control.txt|json`, `gaps.txt|json`, `gap-detail.txt`; `B-*-obs.stage`,
`logout-*.stage`; `scripts/gap_analysis.py`, `scripts/gap_detail.py`; `unit-tests.txt`; raw windows `RAW-WINDOWS.md`.
