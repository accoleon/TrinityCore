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
