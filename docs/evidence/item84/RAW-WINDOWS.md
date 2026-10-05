# Roadmap item 84 - `bot_guide_step.in_vehicle` skip, raw log windows

Slice `item84v`, branch `slice/item84v` @ `4ab3b75fd4` (inner repo), based on `slice/item84`
(`4ab3b75fd423176047987eb475d5b8b0bf901490`, "Item 84: carry Zygor's |invehicle vehicle/scene
marker and skip such a step").

Running binary banner (`Bot 'Trailbot' ...` comes from this process):

    TrinityCore rev. 4ab3b75fd423 2026-10-05 14:23:42 -0700 (slice/item84v branch) (Linux, x86_64, Release, Static)

`Bot.Questing.Debug = 1` in `configs/bots.d/bots.conf`. Guide steps live in
`characters.bot_guide_step`; the "bots" logger writes `logs/worldserver/Bots.log` (the file is
truncated by each worldserver start, so each arm's window below is the one from its own start).

## Fixture

Target row (`characters.bot_guide_step`):

    id = 21797, source = zygor,
    guide = Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70),
    step_order = 108, action = objective, quest_id = NULL,
    coord_frame = zone, coord_map = Northern Stranglethorn, x = 53.45, y = 66.75, no_walk = 0

Its 0-based route index in `ORDER BY step_order, id` over the guide's Alliance steps (the loaded
`Steps` vector, 316 rows) is 232:

    SELECT COUNT(*) FROM bot_guide_step
     WHERE source='zygor'
       AND guide='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)'
       AND faction IN ('Both','Alliance')
       AND (step_order < 108 OR (step_order = 108 AND id < 21797));
    -> 232

One bot: `Trailbot`, guid 6, Human Warrior level 30.

    UPDATE bot_guide_step SET in_vehicle = <0|1> WHERE id = 21797;
    REPLACE INTO character_bot_route (guid, guide_key, step, goal, giveups)
      VALUES (6, 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)', 232, 5, NULL);
    INSERT INTO character_queststatus (guid, quest, status, explored, acceptTime, endTime)
      VALUES (6, 26773, 3, 0, UNIX_TIMESTAMP(), 0);   -- INCOMPLETE: the frontier quest the step group resolves to
    UPDATE characters SET position_x=-12061.9, position_y=-611.914, position_z=13.7046, map=0 WHERE guid=6;

(The quest row is the same fixture convention as `character_queststatus_rewarded` in
`dev-tools/quest-ledger/item84-evidence.log`: the route cursor, the bot's position and the
frontier quest, nothing else. Without it the step's resolved quest reads as "not on the log"
and `SkipSatisfiedSteps` advances past the step before the controller ever sees it.)

Each arm: park the bot (`bots logout Trailbot`), set the row, start the worldserver (the loaded
route is cached for the process lifetime, so a flip needs a restart), then `bots login Trailbot`.

---

## ARM A - `in_vehicle = 1`  ->  SKIPPED

Give the row `in_vehicle = 1`, restart, log the bot in. `Bots.log`:

    Bot guide chain loaded 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)' (zygor): 316 step(s) (faction Alliance only)
    Bot 'Trailbot' resumed guide route 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)' at step 232/316
    Bot 'Trailbot' step 232/316 (objective) quest 0 npc 0: guide point (-12841, -447) is 794 yd away
    Bot 'Trailbot' step 232 (objective) quest 0: guide marks this leg `|invehicle`: a vehicle/scene the framework cannot drive, skipping
    Bot 'Trailbot' step 233/316 (objective) quest 26773 npc 0: no coordinate

Step 232 is entered (the entry diagnostic at line 3 is the same in both arms) and immediately
skipped by the `|invehicle` check - the very next line is step 233. There is **no** `step 232 travel
estimate` line: `LogTravelEstimate` (and the walk it starts) never runs for the step.

## ARM B - `in_vehicle = 0`  ->  ENTERED AND WALKED (the old behavior)

Same fixture, row set back to `in_vehicle = 0`, restart, log the bot in. `Bots.log`:

    Bot guide chain loaded 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)' (zygor): 316 step(s) (faction Alliance only)
    Bot 'Trailbot' resumed guide route 'Leveling Guides\Classic (1-70)\Eastern Kingdoms\Northern Stranglethorn (10-70)' at step 232/316
    Bot 'Trailbot' step 232/316 (objective) quest 0 npc 0: guide point (-12841, -447) is 794 yd away
    Bot 'Trailbot' teleport price: none of its 192 known spell(s) is one of the 709 indexed teleport(s) with a landing closer to the destination than it is
    Bot 'Trailbot' step 232 travel estimate to (-12841, -447) map 0: walk 91 s (approx: great-circle distance, no mmaps path), mount 57 s (already mounted, 14.0 yd/s, approx path), hearth n/a (not closer to the homebind (bot 796 yd, bind 3939 yd)), taxi n/a (no flight master node within 400 yd), portal 605 s (portal 'Portal to Stormwind' (entry 411616, spell 426732), walk 1414 yd to it + 3794 yd from the landing, approx path), transit n/a (no transport from map 0 to map 0 with a pier within 700 yd of the bot and one within 900 yd of the destination), teleport n/a (the bot knows no teleport spell and carries no item that casts one towards the destination)
    Bot 'Furybot' is online beyond Bot.AutoLogin.Max = 1; logging it out
    Bot 'Trailbot' teleport price: none of its 192 known spell(s) is one of the 709 indexed teleport(s) with a landing closer to the destination than it is
    Bot 'Trailbot' [native] rotation spell 6552 REFUSED by the core: SPELL_FAILED_OUT_OF_RANGE (118) from Spell::CheckCast (Spell.cpp:5745 via WorldObject::CastSpell, Object.cpp:2222) at site BotRotationMgr.cpp:5039 (ladder line 12)
    Bot 'Trailbot' [native] is out of melee with 'Venture Co. Geologist' (entry 1096): 10.6 yd, 0.0 s of this fight's 0.0 s
    Bot 'Trailbot' rotation cast verified: spell 107574 landed on 'Trailbot' (hp 11624 -> 11624, aura applied); site BotRotationMgr.cpp:5026

With the marker off, step 232 **is** entered: `LogTravelEstimate` runs and the bot starts the walk
(the travel estimate prices walk/mount/portal), then walks into a nearby mob - no skip line.

## Delta

The only difference between the arms is `bot_guide_step.in_vehicle` on row 21797. With `1` the
controller logs the `|invehicle` skip and advances; with `0` it runs the travel estimate and walks.
