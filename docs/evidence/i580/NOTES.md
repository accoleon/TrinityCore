# Item 580 - multi-dungeon QueueWithoutPlayer refill (slice i580)

Verdict: phase A (the unchanged `bots` tip 558e1cc455) did **not** starve dungeon 1206 / map 1458, so by the task's
stop rule phase B (the fix, 20-min soak) was **not run**. The list-order starvation itself does reproduce on the unchanged
tip, but at the third id (1193 / map 1477), not the last one. The fix is committed and builds; it is unsoaked.

## Staging (both the creation boot and phase A)
- Slice bots.conf: `Bot.AutoLogin.Min = 500`, `Bot.AutoLogin.Max = 500`, `Bot.Dungeon.Enabled = 1`,
  `Bot.Dungeon.QueueWithoutPlayer = 1` (0 on the creation boot), `Bot.Dungeon.DungeonId = 2362 2361 1193 1206`,
  `Bot.Dungeon.PartiesPerDungeon = 25`; worldserver.conf `MapUpdate.Threads = 4` (already the slice default).
- Creation boot (14:48 PST, queue off): the pool created 486 bots (`Pool.roster.created` 486, `filled` enabled 500), 502
  enabled roster bots, classes spread 36-40 per class (13 classes) - not stress573b's 207 warrior / 183 priest.
- Clean start with the worldserver stopped: `clean-start.sql` (every roster bot level 40; no bot group/group_member,
  lfg_data or character_instance_lock row; none saved in maps 2520/2521/1477/1458). Read-back: `level40 513`,
  `bot_group_members 0`, `bots_in_soak_maps 0`, `bot_lfg_data 0`.
- After the boot (14:55:51 PST) `bots resume all` (`283 stopped bot(s) resumed.`): the creation boot had parked 283 bots on
  guide-step stops (`bot_stopped`), which keeps them offline for the same build. Online at 14:56:26: 502.
- Monitor: `monitor.sh` (one `bots dungeon count` + `server info` per ~62 s) -> `timeline-phaseA.txt`;
  per-dungeon `finder.queue` rows: `queued-per-minute.sh` -> `queue-phaseA.txt`.

## Phase A result (ramp 14:56-14:57:30 PST, 14:57:29-15:06:50 = 9.5 min after ramp; 0 restarts, 0 ASSERTION FAILED /
FreezeDetector / Segmentation)

| map (LFG id, list position) | populated min-max after ramp | queued rows (all / after 14:57) |
|---|---|---|
| 2520 (2362, 1st) | 25-25 | 131 / 5 |
| 2521 (2361, 2nd) | 25-25 | 247 / 116 |
| 1477 (1193, 3rd) | 25 -> 1 (falls from 15:00) | 163 / 38 |
| 1458 (1206, 4th) | 25-25 | 125 / 0 |

The initial fill seats every dungeon's full quota (502 online >= 4 x 125 seats). After that:
- Runs on 2520 and 1458 never end in the window (no `Group.run end` rows on those maps): they hold their 25 parties
  and never need a refill, so the last id is not the one that asks.
- Runs on 2521 and 1477 end on the wipe policy (`Group.run end ended_by=wipe_policy`: 1477 25, 2521 14; `wipe` rows
  1477 127, 2521 38). Their members leave and free their quota.
- The free pool shrinks: bots outside a dungeon quest, fail guide steps and park offline (`Pool.park.parked` 125,
  `Pool.logout` 196 in run 2; online 502 -> 370).
- What is free goes to 2361 first because it is asked before 1193 in list order and seats its whole deficit in one
  attempt: `finder.queue result=short` at 15:06:52 - 2361 `122/125` seated, 1193 `7/125` with 2 candidates; 15:07:37
  2361 `104/125` with 23 candidates. Map 1477 populated: 25, 25, 25, 15, 9, 4, 3, 3, 3, 1.

So the cause the fix addresses (list order + whole-quota seating, over-committed pool) is real on the unchanged tip, and
it hits whichever refill-needing dungeon is latest in the list - here 1193, because 1206's runs hold.

## The change (commit on slice/i580, built, not soaked)
`BotLfgMgr::QueueParty`: with more than one id, start at `_queueRotation` (advanced every attempt) and call
`QueuePartyFor(id, now, true)`; one id keeps `QueuePartyFor(id, now, false)` (unchanged behaviour).
`QueuePartyFor(..., oneGroupPerAttempt)`: the attempt's `TakePartySlot` caps are `min(quota, counted + one group)` per
role (tanks, healers, damage) as a single party's composition; `PreferSpecSeats` runs on those seats; a candidate passed
over only by that cap is `finder.candidate verdict=surplus reason=attempt_cap`.
