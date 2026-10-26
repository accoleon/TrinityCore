# Item 867: client area-trigger stand-in (slice-867at, build 26ac07b1c1)

Every command below ran against slice-867at on 2026-10-26 (times are UTC).

## A1 boot
`observe slice-867at logs --match count --grep ASSERT` -> `0	ASSERT`
Server.log: `>> Bot area-trigger stand-in: indexed 3663 AreaTrigger.db2 entries on 217 maps`

## A2 fight in the trigger (A = Barthilas, Human paladin 7)
Run 2 (A was already fighting when it was moved into 197):
`.bots quest Barthilas remove 62`, `add 62` -> status 3; `.bots teleport Barthilas -9825.3 181.4 22.6 0` (kobolds);
waited for `engages`; `.bots teleport Barthilas -9794.5 150.1 24.2 0` at 19:22:13.57; `.bots guide stage Barthilas 13 <Elwynn key>`.
```
INFO Bot 'Barthilas' quest 62 staged (add): status 3
INFO Bot 'Barthilas' teleported to (-9825.3, 181.4, 22.6) map 0
INFO Bot 'Barthilas' engages 'Kobold Tunneler' (entry 475) melee stand-off 5.0 yd (spell 0 max 0.0 yd) at 6.6 yd
INFO Bot 'Barthilas' teleported to (-9794.5, 150.1, 24.2) map 0
INFO Bot 'Barthilas' enters area trigger 197 (map 0)
INFO Bot 'Barthilas' staged at guide 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70)' step_order 13 (index 29)
INFO Bot 'Barthilas' leaves area trigger 197 (map 0)
INFO Bot 'Barthilas' attacking 'Kobold Tunneler' (entry 475, guid Creature-0-1-0-0-475-0000000137, level 30 (for this bot 6), bot level 7, bot hp 85%)
INFO Bot 'Barthilas' engages 'Kobold Tunneler' (entry 475) melee stand-off 5.0 yd (spell 0 max 0.0 yd) at 2.3 yd
INFO Bot 'Barthilas' engages 'Kobold Tunneler' (entry 475) melee stand-off 5.0 yd (spell 0 max 0.0 yd) at 10.0 yd
```
`saveall`; `SELECT guid,quest,status,explored FROM character_queststatus WHERE quest=62 AND guid=23` -> `23	62	1	1`
A engaged Kobold Tunneler before the move into 197, and the same Tunneler after it ("attacking"/"engages" lines on either side of the enter line, all within 10 s).
Run 1 (A moved in, fight after): enters 197 at 19:21:00 UTC, Combat engage 'Kobold Miner' at 19:21:07.8 (events-ABC.log); status 1 after saveall.

## A3 counterfactual (B = Gerrick, Human warrior, levelled 6 -> 7)
`.bots goal Gerrick none`, quest 62 remove/add -> status 3, `.bots teleport Gerrick -9764.8 181.2 24.7 0` at 19:22:35, then
`observe wait --grep "Gerrick' enters area trigger (197|88)" --from now --timeout 60` -> `timeout after 60s: matched 0/1`.
Window lines (quest add -> goal questing):
```
INFO Bot 'Gerrick' quest 62 staged (add): status 3
INFO Bot 'Gerrick' teleported to (-9764.8, 181.2, 24.7) map 0
INFO Bot 'Gerrick' goal set to 'questing'
```
`saveall`; quest 62 for guid 22 -> `22	62	3	0`. Then `.bots goal Gerrick questing`.

## A4 exit
Run 2 window above: `Bot 'Barthilas' leaves area trigger 197 (map 0)` x1 (A walks out on the next step).

## A5 portal hop: BLOCKED (staging)
Landing inside 527 ports the bot: `.bots goal Galthis none`; `.bots teleport Galthis 9946.5 2621.1 1316.0 1` -> enters 527, leaves 527;
after saveall `characters` -> `Galthis	1	8380.6	998.5	29.1` (PortLoc 3621, Rut'theran). The brief's start point is 9.0 yd from 527's
centre (radius 10), so it is inside the trigger.
Router trip over edge 46: not reached. Step 106 (index 238-241) is skipped by SkipSatisfiedSteps (event Guide/cursor/skipped n=4 now_at=242):
its Rut'theran rows need quest_active 26383/26385/28490, and these quests have no quest_objectives rows, so they complete on accept
(`.bots quest Galthis add 26383` -> `status 1 (complete)`). The cursor reaches the guide end and requeues quest 28715 (step 10, Shadowglen).
```
INFO Bot 'Galthis' teleported to (9946.5, 2621.1, 1316.0) map 1
INFO Bot 'Galthis' enters area trigger 527 (map 1)
INFO Bot 'Galthis' leaves area trigger 527 (map 1)
INFO Bot 'Galthis' goal set to 'none'
INFO Bot 'Galthis' teleported to (9946.5, 2621.1, 1316.0) map 1
INFO Bot 'Galthis' enters area trigger 527 (map 1)
INFO Bot 'Galthis' leaves area trigger 527 (map 1)
INFO Bot 'Galthis' goal set to 'questing'
INFO Bot 'Galthis' teleported to (9949.5, 2611.4, 1316.2) map 1
INFO Bot 'Galthis' teleported to (9949.5, 2611.4, 1316.2) map 1
```

## A6 removal
`rg -n HandleAreaTriggerOpcode src/server/game/Bots/` -> `src/server/game/Bots/BotMgr.cpp:516:        session->HandleAreaTriggerOpcode(packet);` (one line)
`rg -n "credited exploration objective" src/server/game/Bots/` -> 0 lines

## A7 cost (Bot.Perf.Enable = 1, 4 bots online = every slice bot)
```
INFO BOTPERF area_trigger_scan bots=4 window_s=60 calls=911 acted=0 total_us=2538 mean_us=2.787 p50_us=4 p95_us=8 p99_us=16 max_us=41 core_pct=0.0042
INFO BOTPERF area_trigger_scan bots=4 window_s=60 calls=959 acted=0 total_us=2474 mean_us=2.580 p50_us=4 p95_us=8 p99_us=16 max_us=18 core_pct=0.0041
```
## Counts (`observe slice-867at logs --log Bots.log --since-boot --match count --grep RE`)
- `enters area trigger` 28; `announced entering area trigger` 0; `re-enters teleport trigger` 0
