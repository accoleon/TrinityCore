# Item 1058 - combat facing for every bot

Slice `slice-i1058`, same staging for every window: 9 roster bots (Halsey warrior, Fanley paladin
Retribution, Kevyn hunter, Phillip rogue, Jayson monk, Wgmage mage, Wgdruid druid, Vpdkrunf death
knight, Elrond demon hunter) questing, with `Bot.Dungeon.QueueWithoutPlayer = 1`, `DungeonId = 12`
(Stormwind Stockade) seating five of them in an all-bot party. Phase B: `Bot.Combat.FacingController = 0`
(build e1b81a152c). Phase D: `= 1` (build 8a0e42cf2d). Phase D2: `= 2` (build cfe5da18ee), partial.

| path | B (off) | D (mode 1) | D2 (mode 2, partial) |
|---|---|---|---|
| swing_bad_facing episodes | 16 | 9 | 1 |
| refused swings in them | 189 | 97 (69 = one 25 s lost-control stretch) | 40 (stunned) |
| facing_refused (UNIT_NOT_INFRONT) | 6 (druid, rotation, start) | 47 (mage, rotation, start, the same lost-control stretch) | 16 (DH: 15 stunned, 1 triggered 199547 during a yield) |
| observer facing packets | 0 (no sender) | 2685 over 364022 stationary ticks (0.74 %), 258 combats | 318 |
| face_hold_end / backward_move | 233 / 4 | 224 / 3 | 0 / 0 |
| arcs per strafed cast | 1.77 (110 strafed) | 1.80 (132 strafed) | - |

Swing episodes per class, B -> D: warrior 3 -> 2, paladin 5 -> 0, hunter 1 -> 1, rogue 5 -> 1,
monk 1 -> 0, druid 1 -> 4, mage 0 -> 1; death knight and demon hunter had no combat in B or D
(Vpdkrunf stopped on Death Knight Starter step 54 `scripted_event_timeout`, Elrond on a Hellfire hop).

Every D episode with the controller engaged is a backward move (point move or chase heading more than
90 degrees off the victim inside melee reach): the no-backpedal rule yields the facing to the path.
The one D episode with the controller off is a lost-control stretch (released by rule). D2's episode and
15 of its refusals carry `unit_state 0x1A/0x2A/0xA` (UNIT_STATE_STUNNED).

D2 ran 15 min with the dungeon party stalled (its tank Halsey stopped `hop_failed` on Westfall step 135
after the restart), so only monk, demon hunter and warrior fought: not comparable to B/D.

## Run 2 (build ac1c5e8d09): side facing for a backward move in melee reach, crowd control apart

A move heading more than 90 degrees off the victim while the bot swings at it in melee reach (or holds a
facing cast on it) keeps its own path; the bot faces the bearing +/- 50 degrees toward the move
(`melee_side_facing`), and the running spline is re-launched over its own points with that facing angle.
Mode 2 is gone. `swing_bad_facing` / `facing_refused` carry `outcome crowd_control` / `cc 1` under
UNIT_STATE_LOST_CONTROL. Counts: `python3 count2.py <Bots.log>`, output in `run2-phase*-counts.txt`.

Staging: 15 roster bots, `Bot.AutoLogin.Max = 15`, finder dungeon 12 (Stormwind Stockade),
`Bot.Dungeon.PartiesPerDungeon = 3`. B2 = controller 0 (05:31-05:44 UTC), D3 = controller 1 (05:44-05:51 UTC).
Party-0-000000000002 (Halsey, Korban, Waylen, Jayson, Elrond) cleared its run in B2; Party-0-000000000003
(Sccjgztvria, Tealth, Scdhbjkyufj, Wgwarr, Waylen) ran through D3 (19 pulls, 65 kills, not finished);
Party-0-000000000001 (Fanley, Kevyn, Phillip, Wgmage, Wgdruid) sat in map 34 with 0 pulls in both phases.

| path | B2 (off) | D3 (on) |
|---|---|---|
| swing_bad_facing (outside crowd control) | 2 (Halsey warrior/73 standing, Jayson monk/270 motion 14) | 0 |
| facing_refused (outside crowd control) | 0 | 0 |
| crowd_control lines | 0 | 0 |
| melee_side_facing chase / tank_step / other (swing) / chase (cast) | - | 144 / 29 / 31 / 1 |
| observer facing packets | 1 | 685 |
| face_hold_end / backward_move | 874 / 0 | 333 / 0 |
| arcs per strafed held cast | 1.0 (717 strafed) | 1.0 (261 strafed) |

## Run 3 (build ac1c5e8d09 code, controller 1): no data, both resumed parties stall tankless

Staging: 15 roster bots online (`./stack.sh party`), `FacingController = 1`, finder dungeon 12, 3 parties.
Seats predicted: tanks Halsey/Fanley/Jayson, healers Korban/Tealth/Wgdruid. At boot (06:05:32 UTC) the
worldserver restored the two persisted groups of run 2 (`groups` guid 1 leader Wgdruid: Fanley, Kevyn, Phillip,
Wgmage, Wgdruid; guid 2 leader Wgwarr: Waylen, Tealth, Sccjgztvria, Scdhbjkyufj, Wgwarr) and moved both into
map 34 with `Group.run.enter what start ... "has_tank":false,"puller":""`. Both sat 0 pulls / 0 kills for 10+ min,
every member logging `Guide.step.hold {"kind":"instance_still_held","map":34,"lfg_state":"dungeon"}`.
The five bots left to queue (Halsey tank, Korban healer, Jayson tank, Scchgoywrfp tank, Elrond dps) show
`tanks 0 healers 0 dps 2` in LFG_QUEUE_STATUS: no party can form (1 dps). `.group disband` is not on the
console and the stale-group sweep (`BotLfgMgr.cpp:1021`) skips a bot inside its group's run instance.
Bots.log of the window: 0 `combat_facing_end`, 0 melee_side_facing; no class measured.

## Run 3b (build ac1c5e8d09 code, controller 1): fresh slice, 3 parties, all six classes fight

Staging: `Bot.Combat.FacingController = 1`, finder dungeon 12, `PartiesPerDungeon = 3`, 15 bots online (guids 9 Halsey,
10 Fanley, 11 Kevyn, 12 Phillip, 13 Korban, 15 Agdem, 16 Waylen, 17 Yves, 18 Jayson, 21 Tealth, 38 Wgwarr, 39 Wghunt,
40 Wgmage, 42 Wgdruid, 45 Elrond). `group_member` was empty before staging. Seats: tanks Halsey/Fanley/Jayson, healers
Korban/Agdem/Tealth, 9 damage. Agdem (level 4) was locked out at first and Wgdruid took the third healer seat; the
third party stayed one damage dealer short until `character level Agdem 14`, then formed (Jayson, Korban, Waylen,
Elrond, Agdem). Window 06:17-06:32 UTC; parties 1 and 2 each finished a run and re-queued (parties 5 and 6), party 3 was
mid-run at the cut. Counts: `run3b-counts.txt` (count2.py output + grep -c); raw log in RAW-WINDOWS.md.

combat_facing_end 379, melee_side_facing 2272, swing_bad_facing 0, facing_refused 73 (72 crowd_control mage/62,
1 refused: Elrond DH 199547 UNIT_NOT_INFRONT angle 179 distance 2.1 unit_state 0x22), face_hold backward_move 6
(Kevyn 2, Wghunt 4, all hunter Steady Shot 56641, distance 0.0 on 4 of 6, strafe 0).
Per-class combat_facing_end: paladin 25 (66: 21, 1451: 4), hunter 60, rogue 18, druid 22, monk 9, demon hunter 35.
Done-when: all six classes covered; swing_bad_facing 0; facing_refused outcome refused 1 (not 0); backward_move 6 (not 0).
