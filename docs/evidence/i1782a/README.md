# item 1782: per-pull plan written before the pull, orders linked to it

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (`finder 3316`, from the entrance), five raid copies per
wave (`--suffix`), staged back to back so the five raids pull within about 30 s of each other; the previous wave's
bots parked first (`park-*.stage`; raid a, staged by `stack.sh new`, logs in again at each boot and pulled once more on
the after-1 build). Target strategy: `auto` (the controller's default; no `.bots controller strategy` line was sent).

| set | build | raids | encounters |
|---|---|---|---|
| before | bots tip af111e03bc6e | a-e | 1-5 |
| `after1/` | 78cf96a90b: pull plan, linker, Nek'zali timeline | f-j, a | 10-15 |
| `after2/` | cc54c2cb33: + a tank's melee-rim stand and a healer's stand match their plan entry, `plan_same_bot` | k-o | 16-20 |

Per set: `encounter-N-ref.txt/.json` (`telemetry i1782a encounter N --ref`), `plan-share.txt/.json`
(`plan_share.py <db> --ids ...`: per pull the plan versions and reasons, the planned share per order kind, planned
against actual cast times). `windows.txt` (`windows.py`): planned against actual time per boss cast, pooled, beside
the reference timeline. `pulls.txt`: every Nek'zali pull. `unit-tests.txt`: `[botpullplan]` and the whole tests binary.
`after2.check` / `after2-check.txt`: `observe i1782a check --since-boot`.

Results:
- Kill time (s): before 139.8, 157.7, 144.8, 145.5, 138.9 (median 144.8); after-1 141.7, 146.8, 144.2, 143.0, 147.3,
  144.4 (median 144.3); after-2 146.6, 139.7, 153.5, 148.3, 142.7 (median 146.6); after pooled n=11 median 144.4,
  worst 153.5, all under 156.1 x 1.25 = 195.1. Deaths: before 1, after 0 (11 pulls). Wipes 0, crashes 0.
- Plan before the pull: every after pull (11/11) had its plan written 30-75 s before the pull (`plan_pull`
  `planned_before` true).
- Orders from a plan entry (kick, group cooldown, external, soak, walk-out, stand; issued in the pull):
  after-1 419/491 = 85.3% (worst pull 81.7%): the unplanned were stands of a tank given the melee rim (not the tank
  stand) and of the two Holy Paladins given a healer stand while the plan had them on the melee rim; after-2 390/390 =
  100% (every pull 100%). No kick orders were issued in any Nek'zali pull (no interruptible cast in her timeline).
- Re-plans: each phase change (phase:2, phase:3 in every pull) and each refused order (refusal:<bot>:<kind>:<reason>,
  group cooldowns refused `busy` at the pull). No member died in an after pull, so no re-plan after a death happened
  on the server; the path is covered by the unit test (`a re-plan after a death keeps the past and leaves the dead
  member out`) and the pre-pull and in-pull death checks in `BotPullPlanOrders::Update`.
- Planned against actual (windows.txt): every timed boss cast within 0.2 s of its planned time from its phase's start
  (Ignition 3.0, Essence Rend 15.0, Possession Barrage 28.0, Restless Amani 40.0 / 22.5 in Stage Two, Soul Transfer
  12.0 / 46.6 and Hungering Pyre 30.0 / 64.6 after the Ritual, Invoke 13.0 in Stage Two). The phase-start casts
  (Ritual of Awakening, Uncoiling) come 2-9 s before their projected start: Stage One's end is projected from the
  boss's health fall, and the Ritual comes at 32-40 s against 45 s projected before the pull. Bloodlust: planned at
  the pull, seen at 0.0-3.9 s.
- Against the reference timeline (YrXcwT3CxzbGtPQg#1): Ignition 3.0 s matches; our script's Possession Barrage at
  28 s against the reference 34 s, and the Echoes' Soul Transfer / Hungering Pyre at Ritual +12 / +30 and +46.6 /
  +64.6 against the reference's Ritual +25.6 / +36.1 and +63.3 / +73.8: the plan follows our script to 0.2 s; the
  script's own timers differ from the reference there.
- The plan's assignees are not yet what the planners choose: group cooldown and external orders land inside their
  planned windows but the healer the plan named issued none of them (`plan_same_bot` false); soak and walk-out
  entries name no bot (chosen at the cast by distance); stands match their bot (`plan_same_bot` true).
