# Damage dealers of Den of Nalorakk: Heroism, critical share, damage per ability

Before: the i1903mj archive, run 3 (eight parties). Log: Warcraft Logs nMqTCFLx9XH31vG6#14 (+24) and seven other +24 logs of the
dungeon. No key was played on the corrected build: the "after" below is a replay or a training dummy, never a dungeon.

## Corrected

| what | before | after | log |
|---|---|---|---|
| Heroism on a boss alone before a large gather, share of the party's damage in it (`tables/lust_replay.txt`, replay over recorded fights) | bb 10.6, cb 13.3, ac 10.3 % | 13.2, 18.7, 16.7 %; the other five parties unchanged | 14-20 % |
| Wind Gust 263806 after Stormkeeper (`tables/wind_gust.txt`) | never ends | ends 9.3 and 9.7 s after (dummies) | 10.0 s, 289 of 1830 s |
| Elemental spender at four enemies | Earthquake 10-31, Elemental Blast 1-5 a run (`tables/spenders.txt`) | 12 Elemental Blast, 0 Earthquake (dummies); at eight 11 Earthquake | 2 and 16 |
| Arms hits on trash in Defensive Stance (`tables/stance.txt`) | 9-26 % | not measured | 0.2-7 % |
| Reflected damage credited to the Warrior | none | not seen | 12.9 k/s |

Wind Gust gave ours up to 16 % haste it should not have, so the earlier Elemental figures are too high.

## Read, not corrected

* `tables/trash_split-*.txt`: with the same number of creatures struck in 5 s ours deal about what the logs deal up to seven
  creatures. Eight or more are struck in 14-18 % of our trash windows, 39-58 % in the logs: gathers, not rotations.
* `tables/crit_split.txt`, `tables/buffs-*.txt`: outside Heroism the critical share is 1.2 (Subtlety), 2.9 (Arms), 3.8 (Elemental) points low.
* `tables/first_strikes.txt`: Devastating Power 1310414 gains 25-37 a minute in the logs, about 29 at our dummies, 24-25 at our bosses.
* `tables/stance_taken.txt`: at bosses Defensive Stance covers damage of 5-10 % of maximum health a second for its whole length: kept.
* `tables/unit-cases.txt`: the `BotLustSchedule` cases, compiled alone.
