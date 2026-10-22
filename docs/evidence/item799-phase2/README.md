# item 799 phase 2 - slice-799

Binary: `TrinityCore rev. abfa05e0ac7a 2026-10-22 10:04:34 -0700 (slice/slice-799 branch)` (dev-loop --force).
Migration: `2026_10_22_03_characters_bot_guide_step_scripted_event.sql` state RELEASED in the slice `updates`;
`wow-sql-migration check` verdict ok.

Slice bot_guide_step (imported routes from tooling 01642b3): 573 rows carry an event over 258 distinct
(source,guide,step_order); the compile's scripted-events.txt has 270 in-scope candidates
(data hold > 0 from smartai/conversation/cpp, or targets_attackable, with a known trigger).

Westfall rows:
    23662 step 16 use 26228/1  use 57761 65700 smartai vehicle_exit smartlist:4250000
    23671 step 21 kill 26232/1 npc 42387 areatrigger 5988 37000 cpp targets_attackable EasternKingdoms/zone_westfall.cpp:742-864

Independent hold check (not the compiler's output):
- `SELECT COUNT(*), SUM(event_param1) FROM smart_scripts WHERE entryorguid=4250000 AND source_type=9` -> `8  65700`
- zone_westfall.cpp ThugSay0..6 ScheduleEvent: 0 (:748) + 5s + 5s + 8.5s + 5s + 8.5s + 5s = 37 s

Compiler: `tools/guide-compiler/tests/selftest.sh` exit 0 (all suites pass).

Live acceptance (Stages A/B): run on binary d4f7fc8a63 (slice/slice-799), GM console staging only
(`.bots quest <bot> add|complete|reward|remove <q>`, `.bots teleport`, `.bots guide stage <bot> <order> <key>`).
`observe slice-799 check --since-boot acceptance.check` -> 13 passed, 0 failed (`acceptance.check.out`).

Bots.log, final boot (d4f7fc8a63), in order:

    INFO Bot 'Bruce' staged at guide 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)' step_order 10 (index 24)
    INFO Bot 'Bruce' step 38: scripted event use:57761 for quest 26228 started (hold 65700 ms, smartai, end vehicle_exit)
    INFO Bot 'Bruce' step 38: scripted event ended (vehicle_exit) after 76168 ms
    INFO Bot 'Bruce' turned in quest 26228 (quest level 15, bot level 15, 1550 xp)
    INFO Bot 'Bruce' step 47: scripted event areatrigger:5988 for quest 26232 started (hold 37000 ms, cpp, end targets_attackable)
    INFO Bot 'Bruce' step 47: scripted event ended (targets_attackable) after 37045 ms
    INFO Bot 'Bruce' turned in quest 26232 (quest level 15, bot level 15, 1550 xp)
    INFO Bot 'Harold' staged at guide 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)' step_order 21 (index 47)
    INFO Bot 'Harold' step 47: scripted event areatrigger:5988 for quest 26232 started (hold 37000 ms, cpp, end targets_attackable)
    INFO Bot 'Harold' step 47: scripted event ended (targets_attackable) after 37040 ms
    INFO Bot 'Harold' turned in quest 26232 (quest level 14, bot level 14, 1450 xp)

The 76 s vehicle_exit is the use cast + seat + SmartAI list 4250000 (65.7 s) + passenger removal; the
hold limit is 65700 + 13140 margin, so it ends on the signal, not the timer.

Defects found by the staged runs and fixed on the branch (each commit message has the run's lines):
- 1fad607dd8: the end signal was checked only in the step's own tick; the fight/retreat and the bound-step
  skip left the step first, so no `ended` line. NoteScriptedEventEnd now runs every UpdateBot tick.
- 615c07bc8e: the scene item was used mid-fight, did not seat the bot, and the hold ran out (79 s) before a
  retry. The use now waits out the fight.
- e2523ca855 + ddb2f9686a: zone_westfall.cpp ThugCredit credits only the invoker (it reads the trigger NPC's
  own, empty tap list), so a bot that joins another's event gets nothing. The act phase re-arms (<= 3) once the
  actors are back alive and immune (the script reset).
- d4f7fc8a63: a bot arriving while the actors are dead (inside the 60 s reset, invoker not cleared) sent twice
  into the ignored window and failed scripted_event_timeout. The start now waits up to hold+margin for an actor.
  Built, not yet exercised by a staged overlap (both later attempts arrived after the reset).
