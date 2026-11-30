# Item 1285: Den of Nalorakk followers stranded in the dream while the tank is in the hub

Slice slice-i1285, 45 level-90 bots (`create9.sh`, `level9.sh`, `gear9.sh`, `parties9.sh`), slice bots.conf
`Bot.AutoLogin.Min = 0`, `Bot.AutoLogin.Max = 45`, `Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = 3051`,
`Bot.Dungeon.PartiesPerDungeon = 6` / `9`. Finder parties play Den of Nalorakk Normal from step 0 in fresh instances;
`stage.check` is the clean-state gate before each round. In this database the snow Ethereal Pyre 616428 is
`bot_nav_link` id 14 (item text: 12) and the hub pyre 616377 is id 13 (item text: 11).
Staging (`stage.py`, `place.sh`): ledge case = the four non-tank members `bots place`d on (4369.3, -4942.1, 109.4)
at y+2, y-2, x+2, x-2 once the tank crossed link 14; wipe case = the four placed at the Hoardmonger respawn
(4251.6, -5283.6, 109.5) once the Sentinel of Winter 244100 died (`boss 1 state 3`). Rows: `case-rows.py`,
`round-tally.py`; raw windows: `RAW-WINDOWS.md`.

## Scope 1 (bots tip d2ccf6b493, no change)

Ledge parties 1, 3, 5: 0 Group.follow.unstick rows, 0 Travel.navlink approach rows, 0 Group.follow.stop phase=none
rows for the 12 placed followers in 4 min; each stood on the ledge with Travel.steer.blocked (Comagea: 808 rows),
e.g. `caller follow, d2 186.0, tries "path:4:no_gain:208.8 bearing:here"`. The anchor is past BotSteer's 80 yd
horizon, so `UpdateStopFollow` walks `BotSteer::MoveTo(anchor)` and never reaches `PickFollowStop`, where item
1258's cut teleport lives (no stop-none row is written either); TryNavLinkApproach refuses link 14 (326 yd > 250).
Wipe parties 2, 4, 6: the followers walked the production path's partial corridor to a ridge above the snow
(4443.5, -5165.9, 151.5) and stood there; Group.follow.unstick why=unreached mode=stop every ~17 s with
slot_path_type 4 ending at the bot; the tank's lead.regroup hold=use_link gave_up at 45 s with the stragglers
gaining (233 -> 169 yd) and crossed alone.

## Changes and rounds

- staged round 1 (c1c5191d06): the ledge followers got no link-14 approach (the walk to the snow mouth is INCOMPLETE
  with 1 polygon, not capped) and were teleported (why=stalled) after 47.5 s; wipe followers walked the wide way
  south (312 -> 530 yd straight-line) and were teleported mid-walk into the mouth, where the stall probe crossed them.
- staged round 2 (8191c3a2c0): 12/12 ledge followers `Travel.navlink approach result=walking link 14 reason follow
  long_walk=true` within 25 s; wipe: the use_link hold `extended` (gaining 4) past 45 s; a member reaching the mouth
  while the tank held it was crossed by the stall probe (reason stalled) and took link 13 back into the dream.
- staged round 3 (c198b9abd4, members never use a use link their tank stands in): table below.

## Staged round 3 (c198b9abd4), seconds after the placement

| party | case | rows | result |
|---|---|---|---|
| 6 | wipe | regroup extended use_link at 45.0 s (gaining 4); the four walk the wide way round the south valley; tank hop 155.8 s; 4/4 `cross crossed link 14 reason follow` at 161.8 s | pass |
| 4 | wipe | regroup extended use_link at 45.0 s (gaining 4); tank hop 159.4 s; 4/4 crossed link 14 reason follow at 165.5 s | pass |
| 2 | wipe, tank crossed before the placement finished (= respawn with the tank in the hub) | 4/4 approach walking link 14 reason follow long_walk=true (27-42 s); 4/4 crossed link 14 reason follow at 323-337 s (re-approach after a 300 s time-out for 3) | pass (slow) |
| 5 | ledge | 4/4 approach walking long_walk=true (12-19 s); 3/4 crossed link 14 reason follow at 333.8-353.2 s; Codpsf approach timed_out at 293 yd from the mouth at 371.7 s, standing in the hub at (4592.3, -4896.8, -17.5) | 3 of 4 |
| 3 | ledge | 4/4 approach walking long_walk=true (13-24 s); the tank Cotankc fought on in the hub and the run went into recovery; at 594.9 s the four re-approached from (4294-4308, -5077..-5102) | not finished when the round was archived |
| 1 | ledge | the four crossed with the tank's hop before the placement landed (hop in flight) | not a ledge case |

Organic parties 7, 8, 9 of round 3 (not staged, up to the Sentinel and the hub): longest out-of-combat stretch of a
living follower more than 50 yd from its tank 2 s, 2 s, 3 s (`staged3-round-tally.txt`); 0 Group.follow.unstick
why=stalled rows. The 9-party organic acceptance round was not run (time budget).

## Round 4 (2a1c2b3a2b: e08e928358 approach release, 94ae7458ef approach progress stall, 906d7dfddd wide-way keep + cost line)

One round, 9 finder parties from step 0 (10:48 PST): wipe A, C, E; ledge B, D, F; organic 10, 11, 12. One `stage.py`
per staged party, each triggered by its own party's row. The `reload config` that stopped the queue at 11:32:03 ended
every unfinished run (`Group.run.end ended_by=no_human`), so the staged cases are read up to then.
The driver's 5 s z check reports `STAGING_DEFECT_fell` wrongly: the members had walked off the ledge down the route
(Codpsa's approach row `from_z 109.4` at 11:22:15, then (4323.1, -5003.3, 99.4) at 11:22:26); no fall rows.

| party | case | result (rows in `round4-follower-rows.txt`) |
|---|---|---|
| C | wipe | hold extended at 45 s (gaining 4); 4/4 `cross crossed link 14 reason follow` 11:25:45 | pass |
| A | wipe | hold extended at 45 s; 4/4 crossed link 14 11:28:51 | pass |
| E | wipe (3 members crossed with the tank's hop before the placement) | Codpsd/e/f long approach, crossed 11:27:59-11:28:16; Coheale `unstick why=stalled mode=teleport goal=anchor anchor_yd 252` 11:28:18 | pass |
| B, D, F | ledge | every long approach `released why=z_change` every 5-10 s (13-24 per follower, to_mouth 400-420 yd): the 10 yd z release measured drift from the start z, and the route descends; no crossing by 11:32 | fail (code defect; 630013d39a measures a fall within 1 s, built, not run) |

Organic (round-tally.py; Nalorakk has no Group.pull.kill row, the bosses are `Group.run.end ended_by=finished` + 3 `boss 2 state 3`):
party 10 (Cotankg) finished, 52 s; party 11 (Cotankh) finished, 2 s; party 12 (Cotanki) finished, 52 s - longest
out-of-combat stretch of a living follower more than 50 yd from its tank; pass.

SearchLongPath cost (Server.log line per minute): 3-368 calls per minute, 1.0-1.6 ms worst single call, at most 331 ms
total per minute (the minute the six staged parties walked); update time diff 1 ms (41 samples) / 2 ms (5 samples). No
bots-tip baseline at 9 parties exists (item 1266 run 3's Server.log has no update-time lines).

## Round 5 (c6b2b6c82b: 630013d39a fall-only z release, c6b2b6c82b stall goal change keeps the window)

PartiesPerDungeon 6 from 11:38 PST: ledge parties 1, 3, 5 (`stage.py`, points within 0.7 yd of the ledge point),
organic 2, 4, 6. No reload during the round. Per follower: `round5-ledge-rows.txt` (`ledge-rows.py`).

| party | result |
|---|---|
| 5 (Cotanke) | 4/4 long approach link 14 at placement; approaches timed out at 300 s in the south valley and were taken again; 4/4 `cross crossed link 14 reason follow` 12:19:23-12:19:49; within 30 yd of the tank +471..+525 s. pass |
| 3 (Cotankc) | 4/4 crossed link 14 reason follow 12:20:03-12:20:28; within 30 yd +446..+466 s. pass |
| 1 (Cotanka) | the tank died alone in the hub (Magma Totem 248666, 12:12:55) and was revived at the dungeon entrance in the dream (12:13:21); the four's approaches released `far_no_nearer` every 2 s and then `own_path_normal`, and they met the tank in the dream (within 30 yd +207..+228 s). The tank then fell to (4237.6, -5546.6, 46.6) (`Travel.steer.fall`, 12:19:15) and all four looped on `Group.follow.unstick why=cut mode=teleport anchor_yd 0` every 10 s. Neither link 14 nor a stalled teleport. |

Organic (run cut at its `Group.run.end ended_by=finished`; 3 `boss 2 state 3`): party 2 12 s, party 4 18 s, party 6
3 s longest out-of-combat stretch more than 50 yd from the tank; 3/3 bosses each. pass.
SearchLongPath cost per minute: 2-121 calls, worst single call 1.5 ms, at most 85 ms total in a minute.
