# ARM-RESULTS — item 221 A/B (`native` vs `voidspark`), Stormwind Stockade (map 34)

Slice `strategyab221`, branch `slice/strategyab221`. Recipe: `ARM-RECIPE.md` (same directory).
The party is fixed at 5 bots (Trailbot/W30 tank, Hadrian/P28 healer, Kuthbert/W26, Thibault/W26,
Jeremiah/W28 dps) and the **only** difference between the arms is `.bots strategy Trailbot
auto|voidspark`. Window per run: **from the run's own `pull 1 of the run` to 150 s later (or the
run's `instance run:` summary if it arrives first)**. The appender carries no timestamp field, so
wall-clock comes from `runwatch.sh`'s timestamped event stream.

Raw per-run log windows: `stacks/strategyab221/logs-A*.log`, `logs-B*.log` (copied out before the
next boot, whose `w`-mode appender truncates `Server.log`); event streams: `evidence-*.watch`.

## Assertions (both arms)

```
.bots strategy Trailbot
arm A: Bot 'Trailbot' strategy: native (the config default)
         policy: ceiling config, wait config; tank held no, peel taunt yes, out-of-melee ladder no
arm B: Bot 'Trailbot' strategy: voidspark (per-bot override)
         policy: ceiling config, wait 0 ms; tank held no, peel taunt no, out-of-melee ladder yes
mysql> SELECT guid, spec_id, strategy FROM character_bot_rotation;
arm A: 6  0  (empty)
arm B: 6  0  voidspark
```

## Runs

<!-- one block per run: the RUN line, then the raw commands and their output -->

