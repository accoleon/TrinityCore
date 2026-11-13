# Item 580 - multi-dungeon QueueWithoutPlayer refill (slice i580)

Verdict: **acceptance not met** on map 1477 only. Phase A (unchanged tip 558e1cc455) is the baseline: the list-order
starvation reproduces at the third id (1193 / map 1477) while 2361 (second) takes every freed bot; 1206 holds because its
runs never end. Phase B (the fix, 21 min after ramp, 0 restarts / cores / ASSERTION FAILED / FreezeDetector /
Segmentation) shares the refill evenly - after ramp 2361 queued 157 and 1193 143 (phase A: 116 vs 38 in 9.5 min) - but
map 1477 still sits at 5-14 populated (6 of 21 samples below 10): its runs end on the wipe policy and the pool shrinks
through guide-step parks, which is outside this change.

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

## The change (commit e6faf20c68 on slice/i580)
`BotLfgMgr::QueueParty`: with more than one id, start at `_queueRotation` (advanced every attempt) and call
`QueuePartyFor(id, now, true)`; one id keeps `QueuePartyFor(id, now, false)` (unchanged behaviour).
`QueuePartyFor(..., oneGroupPerAttempt)`: the attempt's `TakePartySlot` caps are `min(quota, counted + one group)` per
role (tanks, healers, damage) as a single party's composition; `PreferSpecSeats` runs on those seats; a candidate passed
over only by that cap is `finder.candidate verdict=surplus reason=attempt_cap`.

## Phase B (slice/i580 45cfc29700 = e6faf20c68 + evidence; worldserver 15:11:03 PST; ramp to 15:16:24; soak 15:16:24-15:37:16)
Staging: `./dev-loop.sh --stack i580` (banner `TrinityCore rev. 45cfc297006c ... (slice/i580 branch)`), worldserver stopped,
`clean-start.sql` (read-back `level40 513`, `bot_group_members 0`, `bots_in_soak_maps 0`, `bot_lfg_data 0`), same config as
phase A; `bots resume all` after the boot (`3 stopped bot(s) resumed.` - the build change had released the older stops)
and every 5th sample (`monitor-b.sh`: 176, 135, 163, 159, 155 resumed). Timeline `timeline-phaseB.txt`, queue rows
`queue-phaseB.txt`.

| map (LFG id, list position) | phase A populated min-max after ramp (10 samples) | phase B populated min-max after ramp (21 samples) | samples < 10 (A / B) |
|---|---|---|---|
| 2520 (2362, 1st) | 25-25 | 22-27 | 0 / 0 |
| 2521 (2361, 2nd) | 25-25 | 17-25 | 0 / 0 |
| 1477 (1193, 3rd) | 1-25 | 5-14 | 6 / 6 |
| 1458 (1206, 4th) | 25-25 | 23-26 | 0 / 0 |

Online players: phase A 381-481, phase B 339-386 (after ramp).

Fairness oracle (`finder.queue result=queued`):
- Ramp: 30/30/30/30 then 58/60/60/59 per minute (2362/2361/1193/1206) - the four dungeons fill in lockstep, where
  phase A seated 2362 and 2361 first. Ramp populated at 15:13:15: 17/18/18/17.
- After ramp: 2362 56, 2361 157, 1193 143, 1206 60. The two dungeons whose runs end (2361, 1193) split the freed bots
  about evenly; 2362 and 1206 stay near their quota (`surplus party_full` 86 / 67) and take little.
- `finder.candidate verdict=surplus reason=attempt_cap`: 2362 510, 2361 566, 1193 556, 1206 498 (2130 rows).

Why map 1477 stays below 10 (classification: short of runs, not short of a fair share):
- Its runs end on the wipe policy: `Group.run end ended_by=wipe_policy` 1477 35 / 2521 28 / 2520 0 / 1458 0;
  `Group.wipe` 1477 179 / 2521 55. `finder.queue result=left` 1193 225 (148 of them "the run stood down on its wipe
  policy") against 2361 54, 1206 52, 2362 11. A 1477 party lives ~200 s, so 368 `Group.run enter` rows on 1477 hold
  only 5-14 populated instances at a time.
- The pool it refills from is small: online 339-386 and 791 `Pool.park.released gm_resume` over the soak
  (`Pool.park.parked` interaction_no_credit 472, not_takeable 231, hop_failed 136, no_route 85, ...). The 1193 `short`
  rows after ramp: 80, 74 with candidates > 0, mean seated 37.6/125, candidates 1-6 at the end (15:38:23 `1193 39/125`,
  6 candidates). In the same window 2361 got the same share (83 short rows, mean seated 80.9). The equal per-attempt
  share does not weight the dungeon with the largest deficit; with more free bots than four groups per attempt the cap
  is not binding, with fewer the rotation hands them out in turn.
