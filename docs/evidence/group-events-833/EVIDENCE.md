# Item 833: structured log Group events - acceptance on slice-i833

Store: `stacks/active/slice-i833/logs/worldserver/bots-events.sqlite` (archived copy and md5 in `RAW-WINDOWS.md`).
Queries: `stage-a.sql` (run with `sqlite3 -readonly <store> < stage-a.sql`); its output on the acceptance run is
`stage-a-run7.txt`. Text check: `text-gone.check` (`tools/observe/observe slice-i833 check --since-boot`).
Root docs: `root-docs.patch` (`git apply` from the repo root: `docs/bot-events.md` 'Events written',
`docs/structured-log-design.md` Group row).

## Runs (run_id = one worldserver boot)

| run_id | binary | what |
|---|---|---|
| 2 | ff5acfbc98 | first finder run (Halsey, Fanley, Phillip, Yves, Tealth): candidate -> ... -> full clear 3/3, `run.end ended_by=finished killed=91` (written then at close, after the leaves) |
| 4 | 72590f2e72 | restored run ended `wipe_policy` with `run.end` before the leaves; Tealth, logged out by the pool mid-run, came back parked on map 34: `run.leave` watching -> sending -> teleported `to=homebind` |
| 5 | 2cfa971bf0 | QueueWithoutPlayer off: the finder sweep ended the restored run `no_human` and the driver's close wrote a second `run.end party_gone` - fixed in 70c4fde8cf |
| 7 | ae51402bc0 | **acceptance**: Stage B (19:18:30), Stage C (19:18:33-19:19:33), Stage A (19:23:40-19:40:00) |
| 8 | 23649de288 | the stand-down written once (run 7 wrote `wipe.recover stood_down` once per member tick before the leave drained); a fresh finder run on this binary, `stage-a-run8.txt` |
| 9 | 33c63e9b84 | **final binary**: the wedge ledger's startup line reworded (it matched the `group wedge` pattern of check 6 on every boot); boot checks |

## Stage A (run 7): Scdabzohqnj, Korban, Tealth, Jayson, Kevyn

The brief's Postank / Posheal / Posrogue are not characters on this clone; Halsey, Fanley, Phillip and Yves ran
run 2 and were then used for Stage B, whose open-world bot groups no console command dissolves (`.group
disband` / `remove` are in-game only), so Stage A on the acceptance binary used five ungrouped roster bots the
self-queue's own `finder.candidate` rows accept (verdict candidate, era_match).

- Timeline (1a): finder.candidate -> finder.queue queued (era_from 16 -> era_to 5) -> finder.proposal sent /
  accepted -> run.enter (entrance, member x5, start, landing, guide) -> run.sync open/over -> pull.pull / pull.kill /
  Guide.step.* -> wipe.wipe detected/regroup/disengage -> wipe.recover regrouped x2 -> wipe.recover stood_down ->
  run.end wipe_policy -> run.leave (drained, left_group x5, left_run). No finder.teleport: the finder's first
  teleport landed every member (a re-send writes finder.teleport).
- 1b: from the first run.enter to the last run.leave, 383 rows, 1 group (Party-0-000000000003), 1 instance_id (2).
- 1c: run.end (id 78087, killed 59) precedes every member's run.leave.
- 2: 130 finder.* / run.enter|end|leave rows, 0 off LFGDungeons 12 (map 34, difficulty 1, group_size 5, dungeon).
  The core's instance id: `saveall`, then `characters.instance_id` = 2 for all five on map 34 (the core logs
  instance creation only at `maps` DEBUG, MapManager.cpp:102, which the slice does not enable).
- 3: 59 pull.kill rows, 15 entries, 0 not spawned on map 34 (`world.creature`); last kill_n 59 = run.end killed 59.
- 4: finder.candidate per bot 9-16 rows over 3 distinct tuples, 0 rows equal to the bot's previous row (each row
  is a change: in_group <-> dead on deaths); follow.follow 0 consecutive rows with the same (target, state).
- 6: `text-gone.check` PASS (0 lines this boot); 7: Debug.eventlog.dropped 0.
- 8: BOTPERF bot_mgr_update mean 3.022 us (20 windows, 1 132 236 calls); quest_update_bot has no window this boot
  (no bot ran the quest controller: goal none staging and dungeon runs).

## Stage B (run 7): `.bots invite Phillip Yves`

`invite.invite` accepted, inviter Yves, group Party-0-000000000002. The ignored case is not reachable from the
console: `.bots invite` refuses while `Bot.AcceptInvites = 0` ("Bot invites are disabled") before any invite.
No follow.follow row: an open-world bot follows only a real player (`ResolvePartyAnchor`), and a bot-only group
has none, so the follow state never changes; Stage A carries the follow rows (following / puller / nobody / stopped).

## Stage C (run 7): `.bots teleport Jayson 66.8 0.8 -23.0 34`

Jayson (level 28, no group, no LFG state; QueueWithoutPlayer off): run.leave watching (why parked, to homebind) +
wedge.wedge stranded_member/parked known=true (Jayson's own run-4 sighting is the ledger's first) at 19:18:33,
run.leave sending + teleported to homebind at 19:19:33 (Bot.Dungeon.StuckSeconds 60). Level 4/8 bots cannot enter
map 34 (MapDifficulty conditions), and the pool logged extra bots out over Bot.AutoLogin.Max until the slice's
Max was raised to 8.

## Final binary (run 8 = 23649de288, run 9 = 33c63e9b84)

33c63e9b84 differs from 23649de288 only in the wording of the wedge ledger's startup text line.

- Run 8, the self-queue's fresh run Party-0-000000000004 (19:58:31-20:09:51; `stage-a-run8.txt`, queries `stage-a.sql`
  with `r` = run 8, nth 1): 1 group, 1 instance_id (2), 233 rows; `run.end wipe_policy killed 36` (one
  `wipe.recover stood_down`) before the drained + 5 left_group + left_run `run.leave` rows; 78 instance-block rows,
  0 mismatches; 36 pull.kill rows, 11 entries, 0 not spawned on map 34, last kill_n 36 = killed 36; 0 repeated
  candidate / follow rows; 0 dropped. The instance ids follow the core's sequence after the restart (restored
  run 1, then 2, 3, 4); a characters read (the periodic save, no `saveall`) gave `characters.instance_id` = 4 while the store's latest run.enter said 4.
- Run 9 (5 min): `text-gone.check` PASS (0), ASSERT|Crash 0, finder.queue / run.enter|end|leave rows with a NULL
  `lfg_dungeon` 0, Debug.eventlog.dropped 0; finder.candidate rows equal to the bot's previous row 0;
  BOTPERF bot_mgr_update mean 2.452 us (run 8, 31 windows, 1 763 848 calls).
