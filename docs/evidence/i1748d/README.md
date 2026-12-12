# i1748d: planned interrupts by the per-instance controller (item 1748 step 2)

Before: bots ff65eb258189 (event run_id 2). After: slice/i1748d c04dbf7276 (run_id 4); 5dd305bdd1 after it changes
record keeping only (a trailing Skull Bash interrupt effect) and was not measured.

## Method

- Stage `docs/evidence/i1748a/dungeon-party.stage` with `--suffix` rosters (one finder party each; parallel parties,
  one fresh instance each). Slice bots.conf: Bot.Dungeon.QueueWithoutPlayer=1, Bot.Dungeon.DungeonId=3051,
  Bot.AutoLogin.Min/Max 0/5, Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1,
  Bot.Dungeon.PartiesPerDungeon=16 (6, then 16, by `reload config`).
- The Hoardmonger: the guide gives its step up (`Guide.step.failed reason no_progress`, the six offerings are never
  gathered, the boss stays immune) and then gives up Sentinel of Winter behind the Water Door (opens when The
  Hoardmonger is DONE). Each fresh instance got `instance setbossstate 0 3 <tank>` (read back DONE, Sentinel
  NOT_STARTED) as the party entered; the guide's own step 2 then walked the finder party to Sentinel of Winter.
- Before: 15 pulls (rosters a-l, a-d twice); after: 16 pulls (the same rosters re-queued after the restart, plus m-o).

## Tables

- `before-pulls.txt`, `after-pulls.txt` (`shroud.py`): per pull, Winter's Shroud in the pull, and every
  interruptible cast bar from the party's instance entry to the kill (trash included).
- `before-pullscope.txt`, `after-pullscope.txt` (`pullscope.py`): inside the pull, filtered to the pull's party.
- `before-encounters.txt`, `after-encounters.txt`: `telemetry i1748d encounter ID --ref --difficulty dungeon-mythic-plus`.
- `before-trace.txt`, `after-trace.txt` (`trace.py`): Winter's Shroud bars, wasted and doubled kicks with the rows around them.

## Results

| | before | after |
|---|---|---|
| pulls / kills / deaths | 15 / 15 / 0 | 16 / 16 / 0 |
| kill time mean (range) | 22.0 s (16.4-30.7) | 21.3 s (15.8-28.8) |
| Winter's Shroud begun / interrupted / kicks | 2 / 0 / 0 | 0 / 0 / 0 |
| run cast bars begun / interrupted (fraction) | 292 / 220 (0.75) | 342 / 293 (0.86) |
| kicks fired / doubled | 220 / 0 | 293 / 0 |
| outcome rows not-casting / not-interruptible (raw) | 192 | 232 |
| of those with no `interrupted` row of the same bot at that ms | 88 | 70 |

Winter's Shroud: Shattering Frostspike (which summons the Fractured Shivercores) first comes 25 s into the fight
(`TIMER_SHATTERING_FROSTSPIKE`); the bots kill the boss in 16-31 s, so 2 of 31 pulls saw a Shroud bar (before enc 4,
both at +29.1 s, the boss dead 1.6 s into the 3.9 s cast, no kick yet) and 1 more saw Shivercores (after enc 41,
two orders issued 860 ms ahead, accepted, cancelled caster_dead when the boss died).

"Wasted" outcome rows are not wasted kicks: each is the second interrupt effect of a kick that landed (Skull Bash
93985 / 32747, Counter Shot 147362), 0-260 ms after the `interrupted` row. Order board (run 4, whole run): issued 705,
accepted 703, refused 24 (cooldown 14, range 10), fired 389 (340 ordered, 49 own), landed 381, missed 8 (all the
trailing Skull Bash effect, fixed in 5dd305bdd1), expired 0, cancelled 341 (caster_dead 224, not_cast 117).
