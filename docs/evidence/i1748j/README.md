# Planned interrupts on The Lost Explorers (DungeonEncounter 3497, raid finder, map 3004)

Slice `i1748j` at the `bots` tip 2a37bcd224 (no code change). `explorers.stage`: five copies of
`docs/reference/wcl/3497-raid-finder-lost-explorers.stage` (reference McpgXA4FQndCBKh8#1) under the suffixes la..le
(`scripts/multi_suffix.py`), a `defaults` block `goal raiding`, and without the reference file's `raid` block (the raid
finder forms the raids). Slice bots.conf: Bot.Raid.Enabled=1, Bot.Raid.PartiesPerWing=5, Bot.Raid.DungeonId="3318"
(The Serpent Warren: The Lost Explorers, then Sszorak), Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1,
Bot.Debug.SpellHits=1, AutoLogin Min/Max 2/2. The raid finder formed five raids of 25 (mixed suffixes) and each walked
the wing from its entrance; no teleport.

## Pulls counted (encounter id -> instance)

| encounter | instance | result | duration |
|---|---|---|---|
| 1 | 4 | kill | 169.1 s |
| 2 | 2 | kill | 191.4 s |
| 3 | 3 | kill | 179.0 s |
| 4 | 1 | kill | 163.4 s |
| 5 | 5 | kill | 174.7 s |

Per pull: `pull-N-ref.txt/json` (`telemetry i1748j encounter N --ref`, Interrupts and Controller orders tables).
Raw rows: `kicks.txt/json` (`scripts/kicks.py <bots-events.sqlite> <Server.log> --encounters 1,2,3,4,5`), from the
archived files of `RAW-WINDOWS.md`.

## Icebound Flames 1286922 (Scrollsage Iku)

| pull | cast bars | interrupted | fraction | kicks fired | per interrupted | doubled | wasted ordered kicks | Server.log attempts with no bar |
|---|---|---|---|---|---|---|---|---|
| 1 | 6 | 6 | 1.00 | 6 | 1.00 | 0 | 0 | 0 |
| 2 | 5 | 5 | 1.00 | 5 | 1.00 | 0 | 0 | 3 |
| 3 | 6 | 6 | 1.00 | 6 | 1.00 | 0 | 0 | 1 |
| 4 | 4 | 3 | 0.75 | 3 | 1.00 | 0 | 0 | 2 |
| 5 | 5 | 5 | 1.00 | 5 | 1.00 | 0 | 0 | 2 |
| all | 26 | 25 | 0.96 | 25 | 1.00 | 0 | 0 | 8 |

Reference: begun 4, interrupted 4 (1.00), kicks 9, per interrupted 2.25, not landed 0.56.

- No Icebound Flames cast completed: no damage row of 1286922 (or its 1294562) in `encounter_spell` or the
  `Combat.damage.taken` events of any pull.
- The one bar not interrupted (pull 4, cast id 66659, t=60.0 s i1): order 73 issued to Gardrelvarla (Rebuke 96231) at
  60.1 s, accepted 8 ms later, cancelled `cast_ended` at 61.0 s with 2973 ms of the bar left. Server.log
  `[3497 t=61.0s i1] Scrollsage Iku (261843) stage Stage One -> Empowered at 59.9% health`: `boss_lost_explorer::DoAction`
  (ACTION_EMPOWER) calls `me->InterruptNonMeleeSpells(false)`, which ends Iku's own cast 0.9 s into the bar. The kick
  was still in the executor's reaction window (the rotation fires the kick with 1.0-1.8 s left of the 4 s bar).
- The Server.log attempts with no bar: `Cast()` logs before `CastSpell`, so a cast that fails at prepare is logged
  and opens no bar. One is explained by the rows: pull 5 t=156.0 s, Feldridelxlc's Leg Sweep 119381 at 153.1 s (3 s
  stun) on Iku. The others (pull 2 t=88.0/139.1/187.1, pull 3 t=139.1, pull 4 t=88.0/145.1, pull 5 t=132.0) are not
  traced here; none dealt damage.
- Kicks: every `Combat.rotation.interrupt` what=kick of the five pulls (17) is at Icebound Flames; the other 8
  interrupts are Protection Paladin Avenger's Shield 31935 casts that landed on the bar: 7 with no order (board record
  `fired/own`), each cancelling another kicker's accepted, unfired order (`cancelled/other_interrupt`, pulls 1, 2 x4,
  4, 5), and 1 that fired the paladin's own accepted order (pull 1). No cast had a second kick.
- Refusals: `range` 1 (pull 1) and 3 (pull 5), each reassigned to a backup kicker that landed.

## Board `missed` records that are not kicks

Every `missed` kick order in the five pulls is an Avenger's Shield 31935 the Protection rotation cast with no order
(state `fired`, reason `own`, then `missed`): pull 1 44 not_casting + 12 not_interruptible, pull 2 37 + 18, pull 3 0,
pull 4 33 + 13, pull 5 34 + 13. No ordered kick missed. The `--ref` Interrupts table counts them in its `wasted`
column under `(no cast)` and the uninterruptible spells (Blink Nova, Shell Spin, Throw Junk, ...).

## Deaths

Five deaths, all to Throw Junk 1291935 (Trader Gebbo, not interruptible, no kick order): pull 2 four, pull 3 one. No
death to a cast that held an order.
