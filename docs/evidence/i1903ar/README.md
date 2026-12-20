# i1903ar: route pull approach, boon order and Feast of Misery at +24 (item 1903)

Base: slice/i1903aq 9ed051ab2ca (in the merge queue; this branch rebases on bots when it lands). Staging:
`../i1903ai/den-key24.stage` at +24 (affixes 9 10 147), one fresh party per build: `--suffix b` (run 1, telemetry run_id 3,
build d8e0ac4edb7), `--suffix c` (run 2, run_id 5, build b111bd590da), `--suffix d` (run 3, run_id 7, build aa88ce0e6f1).
No GM command after the stage. Readings: `an.py DB RUN_ID SUFFIX` -> `run1-b.txt`, `run2-c.txt`, `run3-d.txt`. Raw windows:
`RAW-WINDOWS.md`. The three runs are sequential because each needed the previous run's fix (one build each).

## Reference (Rq8vjW6TXLaMwYPA#1, route PJQtgX6; raider.io run 26582959; `docs/evidence/i1903d/ref-units.jsonl`)

- Route pulls 1-8 first hit at 21-29 s, the incense at 31 s (inside that fight), route pull 10 at 115 s, 11 at 121 s, 12 at
  124-133 s: the reference takes pulls 10-12 as one pull of 14 (the guide's chain 21 gathers the same spawns).
- The reference's second Spirit of Hunger is first hit at 122 s at (4120.5, -5124.6): spawn 11000625, beside route pull 12.
  Spirit of Hunger 11000518 at (4253.9, -5072.6), 11 yd off the straight line from route pull 9 to route pull 10, is not on the
  route and is never pulled: the reference walks past it. raider.io counts 2 Spirits of Hunger killed in the whole run.
- Feast of Misery 1238687: 4 casts in the reference (36.6, 131.3, 158.7, 184.2 s), 95 leech hits 1238725, 19.4M + 4.1M absorbed,
  ~248k a tick on each of the five for 5 ticks (1.1-1.3M per player per cast, near each member's whole health). The first cast's
  ticks are half absorbed on four members; the healer and the melee answer with cooldowns: Restoration casts Spirit Link Totem 6,
  Healing Tide Totem 8, Astral Shift 8; Arms Die by the Sword 7, Rallying Cry 12; Outlaw Feint 57, Cloak of Shadows 6, Evasion 6,
  Crimson Vial 9; Feral Barkskin 21, Survival Instincts 6, Frenzied Regeneration 18 (`players[].cast_counts` of the stored
  reference). The reference's Spirit fights are short (Spirit 1: 28-62 s, one Feast cast).

## Causes and changes

1. **Route pull 10 wakes Spirit of Hunger 11000518.** The pick filters off-route creatures out of its on-path test
   (`firstOnPath` skips `RouteWalksPast`), so nothing kept the approach out of their aggro radius; and route pull 10's pack is
   guide chain 21 (`bot_dungeon_pull_chain`), whose gather walks the tank from the stop point straight to the chain's first
   creature across the Spirit (run 1: engaged at 1.3 yd, `run1-b.txt` pull 8). New: `BotPullApproach` (pure geometry) and
   `BotPullApproachOrders` (the controller's glue, a friend of BotDungeonMgr): at the commit of a non-engaged pull on a route
   run, the approach to the head keeps out of every creature the pull does not take (alive, aggressive, not fighting, not in the
   committed pack: off-route spawns and other route pulls' spawns), aggro radius + 7 yd; a way round is rim waypoints every 30
   degrees, both sides tried, each leg validated on the navmesh (`PathGenerator`: complete, no leg enters a disk, stretch <= 1.6x);
   the puller walks it (`Step`, before the pack's idle clock) and opens from its end; a chained pull's gather starts from there.
   `Group.pull.approach` rows: `detour` (threats, the creature on the way, waypoints, side), `blocked` (per side why), `ended`.
   BotDungeonMgrPuller only calls `Begin`/`Step`.
2. **Feast of Misery reached no member's projection.** 1238687 is an area aura (PERIODIC_TRIGGER_SPELL, trigger 0, the aura
   script casts the leech 1238725): the timeline's victim classifier (`IncomingShare`, `SpellHasAreaHit`) counted only hit
   effects, so the entry had 0 targets and was never deadly (run_id 3 of i1903aq: `"shape":"single","target_count":0`). New:
   `CarriesDamage` / `PeriodicTriggerHit` (area periodic damage, leech and periodic-trigger-of-a-hit auras carry damage), the
   periodic estimate uses the triggered hit per tick, and SpellMgr names 1238725 as 1238687's trigger (the script still casts
   it from the Spirit). Rotation rows: Restoration `group_cd 108280` (Healing Tide after Spirit Link's window), Arms
   `defend_deadly 118038` (Die by the Sword), Outlaw `defend_deadly 31224` (Cloak of Shadows ahead of Evasion).
3. **The boon walk pulled the incense's packs out of route order.** `BotBoonOrders::Decide` made the boon active at the key
   start; the route picker is skipped while a boon is active, and the walk clear took route pull 2 and the Spirit pack (route
   pulls 6/7/8) on the way. New: the boon waits (`Group.boon.wait`, reason `route_first`, stall clock paused) while a living route
   creature not fighting stands within max(aggro radius + 5, `Bot.Dungeon.WalkClearRange`) of the spawn or the straight walk
   to it; the route's pulls go on in route order.

## Results

| | run 1 (b) | run 2 (c) | run 3 (d) |
|---|---|---|---|
| fixes in | 1 (approach after chain), 2, 3 (aggro radius guard) | 1 (approach before chain), 2, 3 (walk clear guard) | + approach clock fix |
| incense used | +344.8 s (boon walk-cleared the Spirit pack, pull 3) | +331.2 s (after route pulls 1, 2 and the Spirit pack) | +249.9 s (after route pulls 1-3 and the Spirit; i1903aq +215.9 with the out-of-order walk clear) |
| route pull 10 | wipe; chain 21 gather woke Spirit 11000518 (no approach planned: chain first) | wipe; detour planned (4 waypoints) but ended at once (`timeout`, clock underflow), chain gather woke 11000518 | detour walked (4 waypoints, 8.3 s, `arrived`), 11000518 not engaged; chain 21's gather then woke Spirit 11000565 (off route, patrol) at 23.9 s: 16 units, wipe at +539.9 |
| deaths before pull 10 | 2 (Spirit pack, 72 s in) + 1 (Keen-Eyed Striker) | 3 (Spirit pack: its patrol joined route pull 2 at 10 s) + 1 | 1 (Spirit pack, route pull 7 pulled alone as pull 2) |
| Feast of Misery | timeline entry `shape area`, deadly on 4-5 members; Spirit Link 98008, Healing Tide 108280, Rallying Cry, Cloak, Die by the Sword, Barkskin, Astral Shift, Evasion on the first cast; 2 melee died 72 s into the Spirit fight | as run 1 | as run 1 |
| The Hoardmonger | not reached | not reached | not reached |

Run 1 (i1903aq for comparison: the first Feast cast killed both melee at +11.6 s): the first cast is answered with Spirit Link
(order 30, `group_deadly`), Healing Tide (order 42), Rallying Cry, Cloak of Shadows, Die by the Sword, Barkskin, Astral Shift
and Evasion (`Combat.timeline.defensive` rows); nobody dies to it. The deaths come ~70 s later when the cooldowns are spent: the
Spirit fight lasts 135 s against the reference's 34 s.

Pulls, units engaged against the committed pack (the `an.py` tables): every route pull 1-9 engaged exactly its pack in run 3
except the Spirit of Hunger pull (its own Effigies). Route pull 10: run 1 pack 14 / 10 engaged with 11000518 at 12.3 s; run 2
pack 5+9 / 7 with 11000518 at 12.6 s; run 3 pack 14+2 / 16 with 11000565 at 23.9 s (11000518 avoided).

## Still open

- Chain 21's gather (`BotDungeonMgr::ChainGatherStep`) walks the tank straight to each chain creature: its legs need the same
  way round (`BotPullApproachOrders`) - Spirit of Hunger 11000565 (MovementType 2, (4167.0, -5071.4)) stands on the walk from
  11000594 to 11000608. The reference pulls 10-12 (14 units) with Spirit 11000625, not 11000565.
- At +24 the 14-unit route pull 10-12 still wipes this party; the reference holds it with a 34 s Spirit kill and the cooldowns
  above. Bot damage (i1903aq top gaps 4-5) and the Spirit fight length (135 s vs 34 s) are the next readings.
- The Spirit of Hunger patrol (11000504) still walks into route pull 2 (run 2) - the reference pulls it at 28 s anyway.
- `BotPullApproach` has no offline test yet (tests/game).
