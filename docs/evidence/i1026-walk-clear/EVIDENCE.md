# i1026-walk-clear - the guided walk clears its way (Stormwind Stockade, map 34, LFG dungeon 12)

Build: slice/i1026 90f02958c2 (`Bot.Dungeon.WalkClearRange = 30`). Party: Halsey (Warrior, tank, puller),
Fanley (Paladin, healer), Kevyn (Hunter), Phillip (Rogue), Yves (Warlock), levels 11-14, seated by the
all-bot finder (`QueueWithoutPlayer = 1`, `DungeonId = 12`, `PartySize = 5`).

## Result

The staged 5-member run (`Party-0-000000000002`, instance 2) ended `Group.run.end ended_by=finished`
(3 of 3 bosses, 831 s, 28 pulls, 95 kills, 1 death, 0 wipes) followed by `Group.run.leave result=drained`
(`run2-rows.tsv`, last rows).

| per run | baseline i979 (5 runs) | fix, staged run (instance 2) |
|---|---|---|
| seconds to first wipe | 34.3 / 26.7 / 29.8 / 233.8 / 31.3 | no wipe |
| pulls before first wipe | 0 / 0 / 0 / 0 / 0 | 28 (whole run) |
| kills `in_pack=true` in first 120 s | 3/21, 1/9, 6/24, -, 0/10 | 4/34 |
| wipes (`wipe.wipe detected`) | 3, 3, 1, 3, 1 | 0 |
| `run.end ended_by` | wipe_policy x3 (2 runs cut by restarts) | finished, then `run.leave drained` |

`runstats.sql` produced both tables (`runstats-fix.tsv`, `runstats-baseline-i979.tsv`).

The hall: the first `Group.pull.pull result=pulling` (0.2 s after the run start, right after
`lead.regroup gathered`) is `picker=walk_clear` on Petty Criminal at x 93.2; walk_clear pulls follow at
x 122.2 (34.0 s), 151.8 (94.4 s) and Randolph Moloch at 153.6 (150.2 s), each after `lead.regroup gathered`.
The hall was clear at 146 s with 0 deaths. The in-pack share stays low: the first 2-creature pull drew
the hall's prisoners at x 82-103 and the side wings' Riverpaw/elementals (34 kills in 120 s, 30 outside
the committed pack, `run2-first120s-kills.tsv`) - the party survived that fight instead of wiping.

Pickers over the run: walk_clear 8 pulls (target_x 93.2-153.6), proximity 20 (after the guide
ended at 276 s). 6 `gave_up` rows (the close-in watchdog, 25 s).

The one death: Halsey at 542.9 s at (122.1, 48.8), Riverpaw Basher, 5 attackers, the healer 45 yd away;
revived at the entrance at 638.7 s.

## Not counted

The first run on this slice (`Party-0-000000000001`, 4 members: Kevyn was refused the teleport with
`LFG_TELEPORT_RESULT_FALLING` and rolled out of the group) formed before the party was staged and was
carried across a worldserver restart; it is in `runstats-fix.tsv` (two start rows) but not in the table.
It ended `party_gone` 90 ms after `lead.drive finder_complete` (Hogger dead, Lord Overheat not):
`BotDungeonMgr::Update`'s prune asks `MemberStillInRun`, which counts a `FINISHED_DUNGEON` member only
when `run.Ending` is set, so a finder completion before the run's own full clear closes the run.
