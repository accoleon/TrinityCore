# Aura clock: two pairs, one server of this run at a time (item 1914)

With: f43fc493e3718025d49c31b9bc336922e1005688. Without (its parent): 763d86467adb27d685a9468469554c313f7311d3.
Order with1, without1, without2, with2. Each set: 14 parties at +21 of log-22980036 (`set.stage`), the first 250 s of the key, a fresh slice,
`MapUpdate.Threads = 8`, `MapUpdateInterval = 10`, `Bot.AI.IntervalMs = 25`, `Bot.Perf.Enable = 1`, `Load.Locales = 0`, frame pointers in both builds.

## Processor time (processors, seconds 0-250; `persec.txt`, per second `persecond.tsv`)

| | with1 | without1 | without2 | with2 | with against without | spread with | spread without |
|---|---|---|---|---|---|---|---|
| dungeon maps | 2.011 | 2.110 | 1.832 | 1.687 | -6.2 % (pairs -4.7, -7.9) | 17.5 % | 14.1 % |
| without BotAI::UpdateAI | 1.223 | 1.370 | 1.167 | 1.021 | -11.6 % (-10.7, -12.6) | 18.0 % | 16.0 % |
| Unit::_UpdateSpells | 0.209 | 0.361 | 0.300 | 0.172 | -42.3 % (-42.0, -42.6) | 19.5 % | 18.5 % |
| updates a second and map (`extra.txt`) | 98.2 | 79.2 | 84.9 | 96.2 | | | |
| one minute load of the host, median | 37.3 | 64.3 | 52.5 | 47.5 | | | |
| other worldservers, processors | 2.9 | 8.3 | 8.7 | 7.7 | | | |

The sets without the change ran under more load and made 17 % fewer updates, so a processor second holds different work.
Per update (processors / updates a second, ms): dungeon maps 20.5, 26.6, 21.6, 17.5; `_UpdateSpells` 2.13, 4.56, 3.53, 1.79.
The host's 32 processors were nearly all busy (median 29 to 32) in every set.

## Behavior (`behave.txt`, `tank.txt`, `tank2.txt`)

- Ticks a minute of Rend, Deep Wounds, Blood Plague, Flame Shock: within 1 % (p >= 0.64). No channelled aura ticked in the window: not measured.
- Buffs that ran out ended a median -3 to 8 ms after their duration in all four.
- Swings, damage done, creatures fought, deaths (0.14, 0.14, 0, 0): within the spread or p > 0.2.
- **Outside the spread:** tank damage taken 17.09, 19.03, 19.26, 17.14 M (-10.6 %, spread 0.3 and 1.2 %, p 0.079), melee alone 15.90, 17.97, 17.94, 15.92;
  Saved by the Light applied 94.9, 102.5, 100.9, 93.1 (-7.5 %, spread 1.9 and 1.5 %, p 0.011); first creature woken 14.23, 14.28, 14.45, 14.08 s
  (-0.2 s, p < 0.001). The sets with the change parried more (54 and 53 % against 51 and 52 %) and had Dance of Midnight (1264407) on more of the hits
  (40 and 38 % against 35 and 34 %). Whether the change or the lower update rate of the sets without it does this is not determined.
  The pair of `i1914k` had the tank's damage 6 % higher with the change.
- Error lines: no shape in the sets with the change that the others lack; the 6 shapes only without it are DEBUG lines matched by the word "Terror".
  No crash line (`errors.txt` counts two a set: a spell script name with "crash" in it).

## Checks

`unit-tests.txt` (1968 cases pass). `tidy.txt`: 0 new findings; `Unit.cpp` timed out at the tip, so it is not checked.

A slice takes one set of keys, so both were recreated after sets 1 and 2. The first third set was refused for that and staged nothing.
