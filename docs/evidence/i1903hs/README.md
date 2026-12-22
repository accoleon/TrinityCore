# i1903hs: the healer's group cooldowns in a gather (Den of Nalorakk, +24)

Base slice/i1903hf with slice/i1903hl merged in, no conflict. Six parties an arm: counts and medians, no rate. "Lost" is the health the party really lost in the last 5 s, in percent of one member's
health, summed over the members; "lowest" is the lowest member but the tank. Our times count from the tank's stand, the stacked ones and the reference's from the fight's first damage.

## 1. What pressed them

| cooldown | row | values at the press, stacked (i1903hl run 7) |
|---|---|---|
| Healing Tide 108280 | `_kits/group_cd_party.dsl 108280 260`: `party_incoming_pct(6000) >= 260` (line 150 of the compiled row, 6 of 6) | incoming 449-1199%, lost 0, lowest 96-100% |
| Spirit Link 98008 | four of six: a row of its own, by elimination the same kit at 220 (one or two members projected deadly, nobody at 60% or less as the row on line 180 needs). Two of six (rc, re): an order of the planner's deadly window (three members projected deadly) | incoming 223-419%, lost 172-286, lowest 90-95% |
| second Liquid Luster | `_shared/trinkets.dsl`: any member at the stand or under Bloodlust, once the first one's 30 s are over | lost 67-106 |
| Astral Shift 108271 | its own projection (`defend_deadly`, and the party row of 264) | not changed: the references press it at 11-19 s too |

`PartyIncomingPct` adds the members' projected losses with no upper bound: every creature walking in counts at its full melee on the tank. When a pack arrives it reads several times
the party's health before the first hit. The effect of the first cooldown (10-12 s) is all that kept the second one back, hence Spirit Link at 9-10 s. The planner's deadly window
(`Bot.Timeline.GroupCooldownMembers`, 3) reads the same kind of projection: over all of party run 3, bosses included, 44 of 114 Healing Tides and 21 of 98 Spirit Links were its orders. Both paths needed the rule.

## 2. Ordinary gathers show it too

| | presses | lost under 150 or lowest over 80 | lowest at 80 or more |
|---|---|---|---|
| party run 3, first three stands of 12 parties (`ours-cds.txt`) | 54 | 40 | 31 |
| i1903hl run 6, first stand of 6 parties | 9 | 6 | 6 |

Healing Tide came 10.9 s after the stand (median) in party run 3. In run 6 every party recorded to 60 s had spent both by then; the four that used Healing Tide did so at 0.2, 2.7, 30 and 44 s.

## 3. The references (`ref-cds.txt`, 24 logs, first two fights)

| | n | seconds | creatures | lost | lowest |
|---|---|---|---|---|---|
| healer's group cooldowns, +18 and up | 16 | 48 | 10 | 229 (quartiles 107, 319) | 65% (51, 78) |
| the same, all levels | 25 | 39 | 12 | 182 (100, 269) | 63% (44, 76) |
| healer's damage potion, +18 and up | 9 | 25 | 15 | 141 (107, 224) | 75% |

- First fight at +18 and up: the first group cooldown at 16, 27, 39 and 46 s with 12-18 creatures in the fight. Four of the eight logs have none there. A second in the first 100 s: +25 (24 s later) and +18 (9 s later).
- The first-fight potions come at 19-34 s, five of six at 126-211% lost.

## 4. The change

- `BotCooldownPlan::DamageLanded`: outside a boss encounter, in a dungeon party under ten, a group cooldown needs 150% lost with a member at 80% or less, or a member at 40% or less. The projection is still needed as well.
- `BotCooldownPlan::KeptInReserve`: a bot's next group cooldown waits 45 s after its last one, unless two members are at 40% or less.
- Both stand in `CooldownOrderGate` (`group_cooldown_claimed`) and in the planner's deadly window. So they hold for all seven healer specs **and for Rallying Cry**. An order of the board is let through first: the `raid_cooldown` plan of a boss is untouched, but no boss was fought here.
- A healer's damage potion in a keystone, outside an encounter, needs `party_lost_pct >= 120` (new gate).
- 150, 80, 40 and 45 s are chosen from the tables above, not fitted; 45 s has the least support (two logs).

## 5. Two waves on the final build (`waves.txt`, `ours-cds.txt`)

| ordinary map, from the stand | control (i1903hl run 6) | this build |
|---|---|---|
| first group cooldown, s | 0.2, 2.7, 18, 23, 30, none | 22, 27, 32, 37, 38, 47 |
| lost / lowest at the presses, median | 145 / 80% | 198 / 74% |
| Liquid Luster, s | 0.7-4.9 | 2.0-23.6, median 15 |
| one ready at 60 s | 0 of 3 recorded that far | 6 of 6 |
| deaths 0-75 s | 0 | 0 (a Feral died 1 s before a stand to one 981k melee hit) |
| lowest member, 0-75 s | 4-79% (three cut off before 60 s) | 18-43% |

Healing per 5 s follows the health lost in both arms (`waves.txt`). Three control parties end before 60 s, so the later rows compare few parties and do not show that this build heals more or less.

| stacked, 17 creatures, from the first hit | i1903hl run 7 | this build |
|---|---|---|
| Healing Tide, s | -1.2 to -0.2 | 3.0-13.6 |
| Spirit Link, s | 9.1-10.4 | 51.3-59.1 |
| Liquid Luster, s | 0.8-3.0 | 2.4-3.6: 120% is lost by then, so **unchanged** |
| ready at 60 s | 0 of 6 | 0 of 6: Spirit Link had gone out 1-9 s before |
| parties wiped by 75 s | 2 (healer first) | 1 (tc: the tank first, 66 s, to melee) |
| other deaths | none | one Feral, 62 s, Feast of Misery on Razor Dive |

One wipe less in six parties is not evidence of better survival. The tank's `killed` rows at 1 health (ra, rb, tf) are Stagger ticks; it lives.

Rallying Cry on the ordinary map moved from 7-83 s (five uses) to 62-89 s (six) after the first hit; the reference's is at 41 s. Stacked it stayed at 27-33 s. Whether the new gate or the later
Healing Tide (one effect at a time) delays it was not separated.

## What the next party run must show

| read | good | bad |
|---|---|---|
| `Combat.timeline.group_cooldown` in the first three gathers | first one 15-45 s after the stand, a member at 80% or less | within 5 s of the stand at full health |
| the healer's second one | 45 s or more after the first, or two members at 40% or less | both within 20 s |
| members dead with a group cooldown ready and the party at 150% lost | none | any: the thresholds hold too long |
| Rallying Cry | still used in the first gather | missing, or only after a death |
| The Hoardmonger | bellows covered as in i1903hh | fewer: an order is held by the new gate |

## Merge note

- 264_restoration.dsl is **not** touched here. It conflicts with slice/i1903hh all the same: that is hf's `pull_gather` clauses against hh's `party_hit_ms(25)` clauses on the Healing Stream Totem rows, the same as hf with hh alone; keep both. The C++ files merge with hh cleanly. Regenerate `2026_12_18_01_characters_bot_rotation_generated.sql` after the merge (`compile_dsl.py --migration`).
- `CooldownOrderGate` and `PlanCooldownOrders` (deadly window, agents' cooldowns) have the C++ hunks. No new `Bot.*` key.
- The slice's configuration has the five `Bot.Dungeon` keys of the merge round, `GatherMaxCreatures = 11`.

Checks: `checks.txt`. Readers: `stand_cds.py`, `wave.py`, `ref_cds.py` (needs `/tmp/gs/lib.py` of i1903gz and mplus-compare's python). The stacked setup is i1903hl's: `clear-map.sql` and the world part of `stack-first.sql` of i1903gz, undone after the wave.
