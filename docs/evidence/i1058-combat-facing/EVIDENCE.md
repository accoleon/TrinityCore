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
