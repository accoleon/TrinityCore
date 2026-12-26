# Item 1903: swings of one instant, slice i1903wm

**Acceptance: fail.** Several counts are outside 0.75 to 1.33 of the logs, one member still died to hits of one instant in the last round, and the wave took two builds.

Base `bots` 40cea13a799. Build 1 d393b2cc743 (rounds wq, wr), build 2 273aeb3918a (rounds wt, wv). "Before" is 42 whole keys at +21 (i1903wa, i1903vx, i1903vn); the logs are 20 keys at +18 to +25, not scaled by level.

## What the logs say

1. **The attack timer agrees with the logs; the core is unchanged.** With five or more creatures on the tank, over whole keys (`tables/count1-bunches-before.txt`, logs then ours): most swings in 50, 100 and 250 ms 1.99/2.23/2.80 and 1.62/1.84/2.41 (0.81, 0.83, 0.86); seconds with five or more in 100 ms 7.68 % and 3.90 % (0.51); largest share of the tank's health in 250 ms 3.14 and 1.76. Logged packs strike together more often than ours. In the logs the creatures' timers run down under a stun and all that are ready swing within 0.03 s of its end (`tables/stun-release-logs.txt`). One creature's interval: median 2.01 and 2.09 s, mean 2.23 and 2.53 s; from its arrival to its first swing 0.38 and 0.31 s (medians).
2. **Swings at damage dealers** in the first 5 s of a gather: 0.10 a gather in the logs, 0.04 in ours (`tables/count1-2-each-creature-before.txt`).
3. **Raging Squall 1235641**: 2 hits in 20 logs, none on one member twice; ours 7 in 42 keys, three times two on one member in one instant (all in i1903wa). Two logged hits prove no rate. Hits per cast were not counted. Slice i1903wo works on the script; nothing is changed here. **Echoing Maul 1242887**: 19.7 hits a key in the logs, 18.5 in ours; median share of health 0.59 and 0.71, largest 1.01 and 1.20 (first figure logs); victim to its caster 17 and 21 yd, to the nearest member 15 and 11 yd (medians). None of the 6 logged Holy Paladins held Blessing of Sacrifice on the tank at a Maul (`tables/count3-squall-maul.txt`; the Sacrifice reading was made by hand from the logs).

By world update (`tables/world-updates.txt`): 94 to 96 % of the swings in the three archives fall in updates less than 100 ms after the one before, so late updates do not explain their bunches.

## The causes of the named deaths

- **za 36.4, Arms Warrior**: its Execute set off Reap the Storm 446005 on a pack that the tank had struck for 3k to 6k. The rule that leaves unstruck creatures to the tank did not know Execute as an area strike.
- **zk 663.2, Blood Death Knight**: Pulverize 1240280 had hit and stunned it at 659.7 while a Glacial Tomb held it. It cast no Death Strike and avoided no swing for 3.5 s, and 13 swings held back by the Warrior's Shockwave came as that ended. The forecast still took off the learned share of avoided swings.
- **zi 1514.2, Holy Paladin**: its own Maul and the share of the tank's Maul handed to it by its Sacrifice. Its forecast did not count the handed share (87 % ahead, 12.75 % left, above the floor of 10 %).
- **zc 1041.4**: two Raging Squalls, see 3. **zk 665.2**: follows the tank's death; not read further.

## Changes

- `bot_spell_strike_area`: Execute 163201 and 281000 with Imminent Demise 444769 -> 446005; Overpower 7384 with Dreadnaught 262150 -> 315961 (build 2). A strike in a line counts for what stands in the line (`BotAreaReach::LineReaches`).
- A melee stream on a member that is stunned, confused or feared counts every swing whole until that ends (`BotHealProjectMath::SwingShare`).
- A caster's forecast holds what its standing redirect hands it, until the redirect would end itself (`HandedLeft`, `AddHandedDamage`).

These reach every bot in every dungeon, not creatures. No `Bot.*` key.

## The wave

14 parties a round, `MapUpdate.Threads = 4` as the slice came. All parties of a round were placed first. A round ended 240 s after its staging.

| round | build | window | world update ms: median, p95, max | swings in updates 100 ms and more after the one before | deaths in the round |
|---|---|---|---|---|---|
| wq | 1 | first two gathers | 16, 162, 279 | 15 % | qf 122.3 Arms, qg 156.8 Elemental |
| wr | 1 | snow field | 19, 83, 132 | 2 % | rm 43.7 Arms |
| wt | 2 | first two gathers | 51, 175, 232 | 47 % | tl 162.2 Holy, tl 162.7 Elemental |
| wv | 2 | snow field | 46, 143, 292 | 17 % | va 42.9 Holy, vg 135.7 Holy |

**wt and wv ran on late updates**, so their bunches are partly the server's, not the code's; the two builds cannot be compared cleanly. No round had the 362 to 773 ms ticks of i1903wi. Gaps of 1 s and more: 19, all in the first 3 s of wr, none before a death. Updates per minute were not measured (`bots perf` printed no `world_tick` row).

Not every party finished its window: 1 of 14 in wq and 8 of 14 in wt had not cleared the second gather when the round ended.

Counts in the staged windows, as a ratio to the logs in the same window (`tables/windows-before-after.txt`):

| | first: before | build 1 | build 2 | snow: before | build 1 | build 2 |
|---|---|---|---|---|---|---|
| most swings in 100 ms | 0.96 | 1.00 | 1.02 | 0.75 | 0.74 | 0.80 |
| seconds with 5 and more in 100 ms | 1.01 | 1.62 | 1.64 | 0.49 | 0.50 | 0.66 |
| gaps of 1 s a minute | 1.06 | 1.19 | 1.38 | 1.13 | 1.18 | 1.26 |
| p99 share of health in 250 ms | 0.49 | 0.52 | 0.56 | 0.61 | 0.61 | 0.64 |
| tank's damage taken a second | 0.73 | 0.78 | 0.79 | 0.75 | 0.77 | 0.89 |
| swings at damage dealers a play | 0.80 | 0.78 | 0.52 | 0.05 | 0.00 | 0.24 |

The tank's damage a second is inside the band in both windows. The changes do not aim at these counts; the shifts between columns are not proved to come from them.

## Deaths (`tables/deaths.txt`, `tables/perdeath.txt`)

Plays with a death in the first 205 s: 5 of 42 before, 2 of 14 on build 1, 1 of 14 on build 2 (p = 1.0 for each and for both together). In the Frostfang window: 1 of 42 before, 0 of 28 now (p = 1.0). **No effect on deaths is shown.** The snow stage also begins with a gather that is outside that window; rm and va died there, vg after it.

- **qf 122.3 Arms**: Matriarch and Yearling in one instant, 72 % to 0. The Warrior's Cleave struck creatures that the tank had not struck and that had turned on the healer; the rule covers only creatures that attack the tank. Open.
- **rm 43.7 Arms**: Dreadnaught's wave turned an unstruck pack on it. Build 2 answers this.
- **va 42.9 Holy**: two Matriarchs and two Yearlings, 100 % to 57 % to 0 within 0.5 s, Divine Shield ready. Its Sacred Weapon 432616 was the only damage of note on them, but they already ran at the healer before. Open.
- **qg 156.8, tl 162.2, tl 162.7**: Razor Dive 1238439 and Feast of Misery 1238725 over 3 to 6 s in the second gather, not one instant. Lay on Hands was 0.9 s from ready in qg.
- **vg 135.7 Holy**: four ticks of Rotten Ground 1297701 while it stood in it.
- The server played on after wv ended. Deaths after that, not judged: vb 425.3, vd 349.0 and 350.3, vm 319.8.

Nobody had Forbearance.

## Not proved

- That Execute's and Overpower's rows prevent deaths. Before, 6 of 87 first hits of Reap the Storm on such creatures drew a swing (Cleave, already held: 1 of 96). Logged refusals (the rows are throttled): Execute 13, Overpower 6; Overpowers cast in the first 190 s: 496 on build 1, 489 on build 2.
- The stunned-tank forecast: Pulverize hit a tank twice in the wave (rd 322.4 and va 195.4, both alive), too few to judge.
- The Sacrifice forecast at an Echoing Maul: no round reaches Nalorakk. While a Sacrifice stands the Paladin's forecast holds damage in 63 % of its rows, 52 to 57 % before, in other windows.

## Checks

Unit tests on build 2: 823813 assertions in 1885 test cases pass. `wow-sql-migration check`: verdict ok. Boot: `running revision ok: i1903wm runs 273aeb3918a7`. Tidy gate: `tables/checks.txt`.

`first.stage`, `snow.stage` are the rounds' stage files (the later rounds differ in names only). `readers/`: `logs.py` needs `uv run --offline`. `RAW-WINDOWS.md` names the archive.
