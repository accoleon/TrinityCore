# i1903ef: the state members are in at a Feast of Misery 1238687, and what was changed (item 1903)

Offline run on bots 75e66390504 + `slice/i1903dq` + `slice/i1903dy`: no party was staged. Every number below is read from logged runs or
is a replay over them; the effect in play is **not measured**. Ours: i1903dd, df, dn at +24, 574 Feasts, 1992 member-casts without the
tank, 119 deaths in the replay's sample, of which 66 stay with every defensive and trinket right (i1903dy). Reference: 26582959, 4 Feasts, 16 member-casts.

## 1. What is missing, ranked by the deaths it would prevent (`rank.txt`)

Each state put right at the first tick on every member; best cases, no healing counted. The rows overlap, they do not add up.

| state | deaths left of 119 | of the 66 |
|---|---|---|
| no Insatiable Hunger 1238801 | 102 | 44 |
| no other damage in the 5 s | 98 | 48 |
| at most one Insatiable Hunger stack | 112 | 55 |
| full health at the first tick | 114 | 57 |
| Ancestral Vigor on every member | 108 | 59 |
| Ancestral Vigor where the healer could reach | 111 | 64 |
| no Insatiable Hunger, Vigor and full health | 81 | 26 |

- A member with none of these faults dies in 7 of 1308 (0.5%), and none of those 7 is in the 66 (`state.txt`). 40 of the 66 carry Insatiable
  Hunger, 13 are farther than 40 yd from the healer; for 16 the healer is out of reach or casts nothing in the 6.9 s before.
- The reference's 16 (`ref-state.txt`): 15 at 90% health or more at the first tick, one at 59%; 3 with one curse stack, 1 without Vigor.
- The healer in the 7 s before (`noav.txt`): Chain Lightning is its most frequent cast (0.94 a Feast between 7 and 2.5 s before), Chain Heal almost
  absent (0.08 in the last 2.5 s). The reference casts Chain Heal 1 to 8 s before all four (`ref-vigor.txt`) and no damage but one Flame Shock.

## 2. Ancestral Vigor

207400, 10% maximum health for 10 s, from Chain Heal, Healing Wave and Riptide's first heal (talent 207401); the core's proc matches: 1438 of
1446 members healed so within 10 s have it. In 222 of 574 Feasts a member lacks it (24% of members in dd, 23% in df, **4% in dn**, the newest
build: little is left to gain there).

Cause: the rows answer a party-wide hit through `projected_loss_pct(4000)`. That projection counts only the direct hit of a cast its caster's timer
will start, not its ticks, so a Feast is 0 until its cast bar, 2.5 s before the first tick. The timeline has the whole cast 5.9 s before it ends.

Change: gate `party_hit_ms(pct)` (`BotTimeline::PartyHitMs`), the time to the next ability on the timeline that takes pct percent or more of the
maximum health of two members other than the tank. In a party, 7 s ahead, `264_restoration.dsl` casts Chain Heal (Riptide for one member or while
walking) until every member has Vigor with 4 s left, then Riptide on those without. `projected_loss_pct` is unchanged: the personal
defensives read it and would go out up to 1.5 s earlier.

## 3. Insatiable Hunger

A curse, 15% maximum health a stack, 5 at most, 25 s, one more stack on every member per finished cast of a Starvation Effigy 245567. Purify Spirit
77130 (with its curse talent) and Remove Corruption 2782 take all stacks of one member, 8 s cooldown each.

- **The stacks come from Effigies that stay alive, not from slow dispels** (`effigy.txt`, `eff3.txt`). Before a Feast with 2 or more stacks 5.6 casts had
  finished in 25 s, from 2.1 Effigies, the oldest up for 33 to 172 s (medians); before the others 0.6. About two thirds of those casts had a member
  within 10 yd and the Effigies were being hit. In 30 of the 50 Feasts a member had died in the 60 s before. Why they are not killed was not traced.
- The Feral waited 15 s for the healer on every curse (`HealerFirstMs`; its removals: median age 15.8 s).

Change (dispel lane): an aura that lowers maximum health does not wait for a healer that cannot answer it now; the bearer with most stacks first.
Replay (`cursesim.txt`; `hold` is the old rule and fits the log within 1 to 2 points): members cursed at a first tick 12.1 -> 10.8% (dd), 15.0 -> 13.3% (df),
11.7 -> 11.7% (dn). **Small**: two dispels per 8 s do not keep up with a surviving Effigy. The Feral dispels 1.2 to 1.5 times as often.

## 4. No healer damage in the window

Lightning Bolt, Chain Lightning, Flame Shock, Lava Burst and the spare Nature's Swiftness wait while `party_hit_ms(25)` is not -1, in a party. 853 damage casts fell
in the 6.9 s before the 574 Feasts, 12 during the ticks. Over the two archives with it, only Feast of Misery opened the window (`falsepos.txt`).

## 5. Gathers of 12 or more (`low.txt`)

65 member-casts, 22 Feasts, only 5 parties, 17 deaths (7 of the 66). Against smaller gathers: health lost in the 5 s before 0.145 of the maximum against 0.032
(half of it Razor Dive 1238439 of the Keen-Eyed Strikers 241816), under 85% health at the tick 16% against 2%, cursed 32% against 12%. 10 of the 17 also
took more than 0.15 from other sources during the ticks.

**This belongs to the gather size, and i1903dt covers it**: its replay turns the 13-creature choices into 5 (one of them 10) and the 15-creature one into 7, all without the
Spirit's pack (`../i1903dt/replay-late-patrol.txt` on its branch). No healer row or position rule was added: a health floor before the stand
would not have helped, the damage lands after it.

## Replay of the new rows (`replay2.txt`)

In 202 of the 222 Feasts with a member without Vigor the healer had a cast to give, in 176 a damage spell. 310 of 354 members would have had Vigor.
Deaths 119 -> 110, with the answers of i1903dy 66 -> 63. `rank.txt` counts reach more strictly: 111 and 64.

A replay cannot show: whether the casts finish (movement, line of sight, interrupts), what the added Chain Heals and Riptides heal or cost in mana, what
the displaced spells did, how the new state changes the next Feast, or the effect of other branches.

## Offline checks

Clean build and boot (4ea043b1b20), `dsl_rotations 53, dsl_rules 2112, refused 0`; SQL check `verdict: ok`; no DBErrors.log line that the boot before the change
lacks; whole offline suite 338 cases pass (`unit-tests.txt`), new: "Timeline: the next hit on the whole party" and "Dispel planner: an aura that lowers maximum health ...".

## One later combined party run can check

| number | reader | before | expected |
|---|---|---|---|
| healer damage casts in the 6.9 s before a first tick, per Feast | `replay2.py` | 1.5 | below 0.2 |
| members without Vigor at the first tick | `noav.py` | 24 / 23 / 4% | below 5% |
| Chain Heal casts 7 to 0 s before, per Feast | `noav.py` | about 0.1 | 0.7 or more |
| age of a curse when Remove Corruption takes it, median | `curse` rows of `Combat.dispel` | 15.8 s | below 9 s |
| members with 2 or more stacks at a first tick | `cursesim.py` | 4% | no clear change until the Effigies die |

## Merging

`git merge-tree` against i1903dt and i1903dp is clean. i1903eb: `trinkets.dsl` (keep both clauses, as i1903dy says) and the generated SQL; i1903dr: the generated SQL.
Regenerate it with `compile_dsl.py --migration`.
