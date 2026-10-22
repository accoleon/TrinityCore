# item 799 phase 2 - slice-799 (offline checks; live acceptance blocked)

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

Live acceptance (Stages A/B): not run. The brief's staging is a characters-DB write while the bots are offline;
slice-guard refuses every characters write (`a write to the characters database changes a character the
worldserver holds in memory`) and the brief has no `## Staging` fenced block, and no `.bots` subcommand sets
a quest or a route step.
