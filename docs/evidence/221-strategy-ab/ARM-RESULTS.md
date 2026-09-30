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


### run B1 (arm voidspark, direct pass)
```
RUN arm=voidspark strategy=voidspark pulls=0 kills=0 deaths=1 wipes=0 holds=0 resumes=0
window: PULL1_TS .. 03:55:57, 150 s from the first 'of the run' line
threat holders: 
strategy tags whole log:  17 [voidspark] 
voidspark out-of-melee ladder lines: 17
native out-of-melee lines: 0
boss1: none
boss2: none
cursor: Bot 'Trailbot' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (0 step(s) of the guide's order followed so far)
SUMMARY: 
```


### run B1 (whole boot, after the 150 s window - the window above caught the walk-in, not the fight)
```
RUN arm=voidspark strategy=voidspark pulls=0 kills=1 deaths=1 wipes=0 holds=0 resumes=0
RAW  pulls='grep -c pull [0-9]+ of the run' kills='grep -c kill [0-9]+ of the run' deaths='grep -c death [0-9]+ of the run' wipes='grep -c wipe [0-9]+ of the run'
CEIL holds=0 resumes=0 holders=[]
OOM  tagged=[ 18 [voidspark]] native_outofmelee=0 void_outofmelee=18 peel_events=2
PULL1 line=
CURSOR Bot 'Trailbot' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (1 step(s) of the guide's order followed so far)
SUMMARY 
strategy tags:  18 [voidspark] 
```
