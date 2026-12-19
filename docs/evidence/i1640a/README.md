# i1640a: the leader announces the table, the healer wait, the pull and the wipe recovery

Code: `BotInstanceController::NoteAnnouncement` (notice items in `BotOrderChat::View`, `Item::Notice`/`Latest`), drained in
`UpdateChat`; `BotDungeonMgr::Announce` at the conjure place detection, `HealerReadyHolds`, `PrePullHolds` (started), the trash
`pulling` row, the wipe `detected` and `regrouped` rows. A notice line's `Group.controller.chat` row has `kinds=notice`,
`orders` empty and a `notices` count. Unit tests: `tests/game/BotOrderChat.cpp` (53 assertions, 8 cases, all pass).

Staging: `lost-explorers-24-a.stage` (raid finder wing 3318, 24 bots, 3 mages) with Andra (client) joined by
`scripts/join-and-follow.sh` (`.group join`, `.appear <puller>`; GM positioning only); `lost-explorers-25-a.stage` suffix c: no human.
Rows: `notice-chat-rows.txt`.

## Results
- Raid f (human, 283 s window, 18 lines = 3.8/min): Pull 9 (1.9/min), Kick 6, Wipe 2, Waiting 1. Each Pull line is 0.2-0.6 s after
  its `Group.pull.pull pulling` row (10 rows, 9 lines; the 10th, 8 s after the previous, was held by the repeat limit; the code
  now exempts notices from it, unit-tested, not re-run live). `Wipe: recovering` 0.3 s after `wipe.detected` (13 bots killed with
  `.bots kill`), `Wipe: ready` 0.3 s after `recover.regrouped` (87 s later). `Waiting` after `healer_hold held`+`ready` 0.1 s apart:
  one line "Waiting: Tiatekorthf needs a buff, ready" (the two merged in one MergeMs; `Latest` now makes the later replace the earlier).
- Raid g (human): two `Table` lines (one per mage's table), 0-3 s after the `conjure placed` rows.
- Raid c (25 bots, no human, many trash pulls): 0 chat rows (`leader like '%c'`).
- Pull timing: the raid f clear rate matched the i1781a no-human and human runs on the same stage; no separate before-run was made
  (not run).

## Not shown live
- `Waiting: X drinking (n% mana)` (the held rows seen had a missing raid buff or ran 0.05 s), `Pull: X pulls <boss> in 5`
  (no boss pre-pull reached: raid g stalled strung out at the start, 9 min). Both paths are written and compile.
- The final build (notices bypass the repeat limit; latest-state replacement; a notice waits 8 s for a human) was not run with a human
  after its last rebuild; unit-tested only.

## Round 2 (final build b566c6bc40 + 8091c0599d + 912e25da85)
Text fixes: `Table: X placed Refreshment Table` (no article); `Waiting` names a healer for its lower of mana and health
(`X low on mana (n%)` / `X low on health (n%)`); a boss pull after its countdown posts no second `next pack` line (the
`pulling` row of the boss pack fired 5 s after `Pull: X pulls <boss> in 5`).
Staging: `lost-explorers-24-a.stage` suffix j/k (Andra in the raid from before the first gather, join loop `scripts/join-and-follow.sh`);
the 25-member stage with Andra (26) stalled `strung_out`/`cohered_idle` 20 min (suffix i) and ran only after she left; raid n (25, no human)
on i1640a, raid n on i1640b at the `bots` tip 866052210c (before). Rows: `notice-chat-rows-final.txt`, metrics `scripts/pull-metrics.py`.
- Human raid k (final build minus the Waiting text, 24 min): Table 2 (0-9 s after the two `conjure placed` rows), Pull 12 for 12 `pulling`
  rows (11 trash + `Pull: Feldridelxk pulls Scrollsage Iku in 5` at the `prepull started` row; the boss `pulling` row posts nothing),
  Wipe `recovering` 0.33 s after `wipe.detected`, `ready` 0.35 s after `recover.regrouped` (after the human was revived by GM), Waiting 7
  (held and ready merge into the latest state; held 4x between 12 s of pull 8 when healers were at 70-80% health).
  Lines/min over the 23.9 min window: Pull 0.5, Table 0.08, Waiting 0.29, Wipe 0.08; all labels with board orders 3.7.
- No human: raid n on i1640a 0 lines; raid i (human left) 0 lines after she left; i1640b 0.
- Pull timing to the boss pre-pull (no human, before vs after): i1640b (bots tip) 10 pulls in 2.7 min, 3.65/min, median gap 13.0 s, min 7.8 s, deaths 0;
  i1640a raid n 9 pulls in 2.4 min, 3.78/min, median gap 12.5 s, min 8.5 s, deaths 0. Human raid k: 11 pulls, 2.0/min, median gap 11.4 s, min 8.0 s.
- Not shown live: a Waiting line with the new `low on mana (n%)` text. `.modify mana 1` sets the maximum, so the percent reads 100 and
  the hold that followed was for health; the stage's own start-of-run hold (mana 0% to 40%) fired before a human joined (correctly 0 lines).

## Round 3 (c823c84403: one `Waiting:` held line per pull, one end line)
Code: `Run::HealerAnnouncedPull` / `HealerAnnounceEnded` (BotDungeonMgr.h); `HealerReadyHolds` posts the held line only for the first
`held` of a pull number, and `ready` / `pulling anyway` only after a held line was posted for that pull, once. `healer_hold` rows unchanged.
Rows: `round3-rows.txt` (query `/tmp/q.sh` equivalent: pull/healer_hold, pull, prepull, non-Kick chat rows of the last run).
- Raid n (suffix n, human in the raid before the gather, characters reused at full mana): `held` (Andra `needs a buff`) 4.0 s then `ready`;
  chat posted one line, `Waiting: ready` 1.6 s after the `ready` row (the held line was replaced by the later state inside one merge window).
  1 held row, 0 held lines visible, 1 ready line.
- Raid p (fresh characters, human in the raid before the gather): 0 `healer_hold` rows, 3 Table lines for 3 `conjure placed` rows
  (0-11 s after), then the run held in the `strung_out`/`gathered` regroup loop for 11+ min (Seiglukreixp/Thavumarthp straggler, `cohered_idle`
  stuck rows) with 0 pulls: item 1904. No boss pre-pull reached.
- Not shown live: the `low on mana (n%)` Waiting line (the fresh-character start-of-run hold with 0-40% mana fired only in suffix l, where the
  client character was still in a stale group, so no human was in the raid), Pull/Wipe counts, the multi-pull per-pull table.
