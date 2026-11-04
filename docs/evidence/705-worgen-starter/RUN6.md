# Run 6: 14382 Two By Sea, 14465 To Greymane Manor, 24438 Exodus

Slice `slice-i705`, branch `slice/slice-i705`. Bots `.bots create <name> 22 1` (Worgen warriors) in `staged` mode. Each
one gets its chain with `.bots quest <bot> reward <id>` and its head with `.bots quest <bot> add <id>`. It is then moved
with `.bots teleport` and placed with `.bots guide stage <bot> <step_order>`.
Acceptance: `observe slice-i705 check --since-boot docs/evidence/705-worgen-starter/run6-acceptance.check` returns
15/15 PASS on build b1ae208829 (one boot). The extracts are `run6-events.txt` (this run) and
`run5-baseline-events.txt` (run 5's failures). The raw files are listed in `RAW-WINDOWS.md`.

| head | staging | trigger -> observable (UTC, b1ae208829 boot) |
|---|---|---|
| 14382 | Wcatb: 30 rewards through 14367, add 14382, teleport (-2010, 2605, -2), stage 62 | Anson 36397 credit 04:53:42 (previous boot, same floor fix); Morris 36399 credit 05:08:38; turn-in to Godfrey 36290 05:10:08 |
| 14465 | Wmanorc: 47 rewards through 14405/14416, add 14465, teleport to Gwen 36452, stage 97 | staged 05:17:32; turned in to Queen Mia 36606 05:19:13 |
| 24438 | Wexodb: 50 rewards through 14467, add 24438, teleport to King Genn 36743, stage 101 | staged 05:17:35; carriage 44928 spell_click `credited` 05:18:07; turned in to Prince Liam 37065 05:19:49 |

## Causes and fixes

| head | cause (the line it shows) | fix |
|---|---|---|
| 14382 deck walk | Run 5's Wcatapult: on the hold (z 0.9) the target layer flipped between `engage Forsaken Sailor ... line 21` and `yield` every ~1.5 s, with `in_the_way` going 1 then 0. The sailor stood on a deck 12+ yd above. The corridor test is 2D, so the sailor counted as on the route. Each yield cleared the unreachable timer, so the bot never reached Anson and stopped with `hop_failed ... 38 yd left`. | `BotTargetMgr::BuildInTheWay`: a creature more than 4.5 yd above or below the bot, out of its line of sight, is not in the way. |
| 14382 second captain | Wcatb (Anson credited) sat on step 160 `kill Captain Anson |q 14382/1` at Anson's spawn (respawn 7200 s). The row is imported `bound 0` with no `complete_cond`, and `DoKill` advanced only once the quest was complete. Morris is on the other ship, steps 65-67. | `DoKill`: when the row's own Zygor `|q q/n` objective is full, the row is done. The bot then took the second catapult, aimed at Morris (134.9 yd) and killed him. |
| 14465 | `Travel.steer.leg path_type 33` (NORMAL with PATHFIND_SHORT) had 74 points: a 344 yd path, cut at TC's point limit, toward Mia 23 yd away. BotSteer never re-plans a direct leg while it runs, so the 45 s watchdog fired with `hop_failed ... 18 yd left` (runs 4 and 5). | `BotSteer::MoveTo`: a direct leg flagged PATHFIND_SHORT is planned again every 2 s. Wmanorb at 04:49:56 had a SHORT leg of 74 pts / 295 yd. At 04:49:58 the re-plan was NORMAL, 20 pts / 77 yd, and the turn-in followed at 04:50:09. |
| 24438 | Spawns of 44928 and 38755 were missing (migration 2026_11_03_10, which cites wowhead uiMap 179 and the SpellEffect 73081/763295 check). The bot clicks the carriage, the click itself credits the quest, and the bot walks to Liam. | Data from run 5, committed this run. |

## Left open

- **24438 walk from the manor (intermittent).** From the tower, some starts reach the manor ground floor (z 127.6)
  at (-1600, 2582) or at the south room (-1603, 2536). From there `steer.blocked` tries `direct:10` (NOPATH|SHORTCUT)
  and every bearing gets type 10, except -60, which gets 36. The bot then stops with
  `hop_failed ... 68/87 yd left`. Run 5's Wmanor got a NORMAL 43-point path from (-1596.6, 2579.5) and arrived.
  Wexodb arrived in 32 s from the tower on b1ae208829, and Wmanorb left (-1600, 2582) after a restart on 9690ab599f.
  A rule that rejected a cut-short path bringing the bot no closer (742099b03f) changed nothing and was reverted
  (9690ab599f). Not settled: the start or end poly is invalid for that phase's terrain-swap navmesh (`.bots position`
  reads map 638), or the A* runs out of nodes. Next run: log the start and end poly refs of that PathGenerator call.
- The `|invehicle` leg after the launch logs `a vehicle/scene the framework cannot drive, skipping`. That is the
  correct exit: the bot has already left the catapult, and steps 159 and 160 follow.
- Past this item: Wcatb gave up 14395 (`objective_no_credit`: objective 256573, creature 36450, has no spawn).
