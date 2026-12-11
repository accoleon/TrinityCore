# i1748b: encounter, timeline and kick boards in BotInstanceController

Before: bots 1c11bec331 (worldserver run 1 of the slice event log). After: slice/i1748b 35af673a9e (run 2).
Same slice, same build flags (dev-loop Release), same bots.conf both sides for the measured pulls.

## The change

- `BotInstanceController` holds three boards under its mutex: `BotEncounterBoard` (tactic claims, tactic targets,
  last cast per verb, kit log, hazard sides), `BotTimeline::Board` (fights/lists, external claims, group cooldown
  claims, group-deadly clocks), `BotKickBoard` (interrupt ranks, interrupt claims, step-in walks, kick engage clock,
  kick pass marker).
- Rule for callers outside a controller: a bot, unit or list on an instance map that has a controller uses the
  controller's copy; every other caller (open world, battleground, an instance with no driven run) uses the
  process-wide copy under its old mutex (`TacticMutex`, `HazardSidesLock`, `BotTimeline::_lock`,
  `BotRotationMgr::_interruptMutex`). `BotBoardRef` picks the copy and holds the lock. The controller's lifecycle is
  1a's (created on a driven run's first member tick, released when its last run ends or on instance unload); no
  controller is created for more maps.
- Locks: controller -> BotCombatMetrics::_mutex -> BotDungeonMgr::_navMutex; the four old mutexes guard only the
  process-wide copies and are leaves taken after a controller. A thread holding a controller only try-locks another;
  a board lookup that cannot take it uses the process-wide copy (`BotInstanceController: instance N busy` debug line:
  0 in this boot).
- Teardown: `BotRotationMgr::StopBot` / `CountBotState` walk the process-wide kick board and every controller's;
  `LeaveRun` drops the bot's kick board entries with its place; a dropped controller hands its open timeline fights
  to the process-wide board (`BotTimeline::AdoptFights`) so the sweep still writes their summaries.
- The party part of `UpdateKickAssignments` is `PartyKickPass` (same code, same trigger: the first member to read a
  new list), working on the kick board of the bot's instance.
- Not moved: `NoteCarriedEnd`'s burst spot is a `BotHazard::NotePendingImpact` entry in BotHazard's pending-impact
  list (shared with boss-script impacts); it stays there.

## Method

- Nek'zali: `nekzali.stage` (i1748a) staged with `--suffix` rosters, reached through the raid finder
  (`goal raiding`); bots.conf Bot.Raid.Enabled=1, Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1,
  Bot.Debug.SpellHits=1. The raid finder forms one raid at a time; rosters requeue after a run, so most pulls are
  roster `a` (24 bots) plus `Baehelkb` (Kraenella of roster a failed to stage: account shared with Baehelka).
  Pull 5 is roster b plus Baehelkc. Raid composition per pull is identical in spec and gear.
- Den of Nalorakk: `dungeon-party.stage` (i1748a) with `--suffix d` (before) and `--suffix h` (after),
  Bot.Dungeon.QueueWithoutPlayer=1, Bot.Dungeon.DungeonId=3051, AutoLogin 0/5, run alongside the raids on both sides.
- Before pull 1 used AutoLogin 2/2; before pulls 3 and 5 and every after pull used 0/5 (the dungeon setting).

## Results

- `pulls-side-by-side.md`: Nek'zali before 1, 3, 5 vs after 6, 8, 13 (telemetry encounter --ref JSON).
- `nekzali-event-counts.md`: event counts per pull.
- `twinfangs-side-by-side.md`: The Twin Fangs (the raid's second boss, the raid's kick load) before 2, 4 vs after 7, 10.
- `dungeon-event-counts.md`, `before-dungeon-trace.txt`, `after-dungeon-trace.txt`: Den of Nalorakk decisions.
- `evcount.py`, `trace.py`, `sidebyside.py`: the scripts that made these tables from the event log.
- Raw event log: see RAW-WINDOWS.md.

## Trace of the values outside the before spread

Nek'zali (before 203.7-217.7 s; after 214.9, 198.5, 190.8 s):

- Possession Barrage (spell 1292034) is the walk-out cast 1284103's landing: 100 hits at 34 s in all six pulls, plus a
  second landing at ~206-216 s only when the pull lasts that long (enc3 217.7 s: 50 hits; enc6 214.9 s: 100 hits;
  enc1/enc5/enc8/enc13 ended first). enc6's 9.22 M is the second barrage, a function of its duration (inside the
  spread). enc8's 2.77 M: the same 100 hits at 34 s with lower raw damage; the walk-out target there was Vorgufena
  (Hornarbrisa took the boss first and Vorgufena taunted at 20.0 s, the per-bot tank-swap rule in BotAI), in the
  before pulls Hornarbrisa.
- Savage Bellow 0 in enc6: no Venomfang Juggernaut trash joined that pull (5.4 M on it vs 11-12 M before);
  a pull-composition difference of the trash pull, before the boss.
- enc6 death (Lelkraela, the lowest item level, 2:20, Slithering Flame) and its stand_release 45 / stand_walk 319:
  `UpdateEncounterRoleStand` released ranged and healer stands with `no_slot` at 34-47 s (hazards on the stand arc,
  BotHazard's store, not a moved one); the healer stood 82 yd from Lelkraela when it died.
- Durations: the phase boundaries carry the difference: Stage One ends at 63/67/61 s before vs 67/59/55 s after,
  the intermission lasts 95/99/94 s before vs 93/93/86 s after. The group cooldown, external and tank-swap
  sequences (trace.py enc N) take the same windows (31/37 s, ~97-105 s, ~200 s) in the same kind with a different
  healer per window in every pull, before pulls included; no kick happens in this encounter.

Den of Nalorakk: the before run (fresh instance 3) and the after run (fresh instance 6) diverge before the first
pull: before, the healer entered at 13% mana (`Group.pull.healer_hold` 45 s, first pull at 95 s, a patrol);
after, no healer hold, the first pull at 52 s (`engaged` by a Keen-Eyed Striker). No board is read before combat.
The before run then stopped at pull 15: the Nalorakk guide step's waypoints were skipped (d2 534-874 yd) and the
step gave up (`no_progress`, 60 s), the lead's anchors gave up one per minute; the after run cleared the dungeon
(finished, 51 pulls, 173 kills, 0 deaths, 1387 s). Kick assignment (cast bars = `Combat.timeline.entry` added, interruptible, source cast_bar, of the run's party):
before (pulls 1-15) 10 Earth Bolt cast bars, 9 kick_assign (all Earth Bolt), 8 kicks, 8 landed; after (full run)
38 cast bars (Earth Bolt 26, Frigid Roar 5, Lightning Bolt 5, Arc Lightning 2), 31 kick_assign (Earth Bolt 21,
Lightning Bolt 5, Frigid Roar 3, Arc Lightning 2), 31 kicks (27 assigned, 4 the rotation's own), 31 landed.
Earth Bolt assignment rate: before 9/10, after 21/26.
