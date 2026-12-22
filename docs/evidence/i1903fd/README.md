# i1903fd: why the Brewmaster dies at +24 (item 1903)

Offline run on `slice/i1903ea` c38aad0972a merged with `slice/i1903es`. No party was staged; the changes are not measured in a run.

## Result

Our tank does not die to more damage or fewer brews than the reference: it takes less than half the melee damage per minute and drinks
as many brews. It dies in peaks. Two causes in the merged code were found and changed:

1. **Nobody takes the Territorial Matriarch's enrage off.** Mother's Wrath 1238053 (+50% damage a stack, dispel type 9) is up for
   58-64% of her swings on our tanks (68% in dj) and 9-14% on the three logged tanks. Our bots cast Soothe 2908 and Shiv 5938 zero times.
   The gates `target_dispellable(9)` and `dispellable(9)` asked for a harmful aura, and an enrage is a beneficial aura on its
   bearer, so no row could see one.
2. **Fortifying Brew is spent at full health.** The `self_deadly` row cast it at a median 98% health with 3 attackers; the logged
   Brewmasters mostly cast it at 39-97% health with 5-18 attackers.

| replay, deaths | dd, df, dg, dn (108 tanks, 88 logged deaths) | dj, held out (45 tanks, 41 logged) |
|---|---|---|
| before, healer in reach | 26 | 24 |
| after, healer in reach | **5** | **16** |
| before, healer as far as logged | 41 | 25 |
| after, healer as far as logged | **18** | **19** |

`replay-final.txt` has each change alone. On dd-dn most of the gain is the dispel (26 to 6 alone); Fortifying Brew alone gives 26 to 16.
On dj it is the other way round: Fortifying Brew 24 to 17, the dispel 24 to 23. "Before" is not the archives' tank: it is the merged
rules with Insatiable Hunger held at one stack. With the logged brews and curse stacks the merged rules give 52 deaths for the 88 logged
(healer as far as logged) and 28 for the 41 of dj (`left.txt`, `left-dj.txt`).

The goal, no tank death, is **not** reached by the replay: 5 and 16 are left.

**A Stagger tick cannot kill.** Its spell 124255 has `SPELL_ATTR9_CANNOT_KILL_TARGET`: the reference tank is left at 1 health by a
375,816 tick at 58.0 s (`cheat.py`). The core has this rule (`Unit::DealDamage`), and none of our 129 logged deaths is a tick's
(`killtick.txt`; the one listed as Stagger, dd/5xf 1623 s, is The Hoardmonger's 1234846 landing in the same millisecond). The replay of i1903eq counts a tick that empties the tank as a zero, so its 322 and 121 are too high as death counts.

## Death table

Level 24 only; the last 15 s of each death (`deaths.txt`, `deaths-dj.txt`; `deaths.py`).

| class of death | n | swings, share of intake | attackers | Celestial Infusion up | Purifying Brew charge left | healer over 40 yd |
|---|---|---|---|---|---|---|
| boss, healer alive | 26 | 24% | 1 | 18 | 19 | 25 |
| pack, maximum health cut by Insatiable Hunger 1238801 | 20 | 90% | 4 | 15 | 10 | 13 |
| pack, healer alive | 17 | 79% | 6 | 11 | 9 | 10 |
| pack, enraged Matriarch | 15 | 100% | 6 | 14 | 9 | 1 |
| boss with an enraged Matriarch | 5 | 89% | 3 | 4 | 3 | 2 |
| others (nobody or no healer alive, boss with the curse) | 5 | | | | | |
| **dd 50, df 14, dg 22, dn 2** | **88** | | | | | |
| dj: at the boss, nobody else alive | 36 of 41 | 33% | 1 | 24 | 16 | 5 |

- Intake by source: Territorial Matriarch swings 43.4%, Thornclaw Gatherer 9.3%, Spirit of Hunger 8.8%, Keen-Eyed Striker 7.9%, The
  Hoardmonger's swings 6.6%, Spoiled Supplies 1234734 5.0%, Feast of Misery 1238725 4.5%. Stagger ticks are 37% of the health lost.
- Shuffle is up 82-100%. Fortifying Brew was up in 24 of the 88 and on cooldown in the rest; it was ready and unused in none.
- dj: The Hoardmonger's swings 28.9%, Spoiled Supplies 25.2%, 1245593 11.0%.

## Comparison with the logged Brewmasters

`compare.txt`, `defensive-plan.txt`, `healing.txt`, `matriarch-swings.txt`. The cached logs hold only **three** Den of Nalorakk Brewmasters of
+21 or more, all +24 (the reference, vR8tTGzc4XkYZJBN#5, GTX9FJpVA7yBbQYc#4), not four.

| measure | the three logged | ours (dd, df, dg, dn) |
|---|---|---|
| swings per second | 2.29 / 2.25 / 1.77 | 1.09-1.33 |
| dodge; at 7-10 swings in 2 s | 54%; 51-55% | 65-67%; 56-58% |
| miss | 2.3-2.7% | 4.5-5.1% (creature miss chance changed by i1903ei, in this merge) |
| melee damage before absorbs, M per minute | 35.6 / 35.1 / 28.4 | 13.3-16.2 |
| staggered | 63-68% | 74-77% |
| landed Matriarch swing, median | 931-976k | 1589-1794k (dn 1079k) |
| landed swings of the other creatures | | 1.07-1.18 times the logged (creature damage changed by i1903ee, in this merge) |
| Purifying Brew, Celestial Infusion per minute | 9.8-11.4, 2.9-3.2 | 11.3-12.5, 2.6-3.6 |
| Fortifying Brew, Black Ox Brew, Niuzao per minute | 0.36-0.57, 1.0-1.3, 0.49-0.58 | 0.72-0.81, 1.3-1.4, 0.44-0.53 |
| time with 6 or more attackers | 39 / 35 / 25% | 4-8% |
| swing timer of a creature, median and late swings | 2.0 s, 2-22% late | 2.0 s, 2-7% late (Spirit of Hunger 21%) |
| own heals, effective M per minute | 13.0 / 12.6 / 9.7 | 3.5-4.1 |
| heals of others on the tank below 60% health | 97-138k per second | 60-95k (dn 142k, 2 samples) |

- Dodge at equal swing density differs by 1-5 points: Elusive Brawler has more time to stack between fewer swings (i1903ei).
- Kiting: the logged Thornclaw Gatherers and Frigid Maulers swing late 11-22% of the time, ours 4-5%. It is worth at most about a
  tenth of the gatherers' swings; nothing was changed for it.
- Plan per pack: the logged tanks use Fortifying Brew at 5-18 attackers in nearly every pack cast, 85-419 s apart, and Niuzao
  every 120 s on whatever is there. At bosses they cast Fortifying Brew at 81-99% health.

## Who takes the enrage off in retail

`disp.py` (`retail-dispels.txt`) reads the dispels of the cached +14 to +24 logs. Every +24 party with a rogue or a druid removes Mother's Wrath, with Soothe
1-9 and/or Shiv 1-8 times a run; of 31 +24 runs only the one with neither class does not. Reference: Shiv 4, Paralysis with Pressure Points
(logged as 457389) 3, Soothe 1. Our Feral has Soothe and our Outlaw has Shiv in the stage's talents (`talents.txt`; the string reader
does not align for the monk's second tree, so Pressure Points is unread). Paralysis adds nothing in the replay
(`replay-dispels.txt`: 5 deaths with and without it) and was left out.

## Changes

- `BotDispelPlanner.h` `DispelOffers`: a dispel takes harmful auras off a friend and beneficial ones off an enemy, never a passive one,
  as `Unit::GetDispellableAuraList` does. `BotRotationMgr.cpp` `HasDispellableOfType` (was `HasDebuffOfType`) uses it; offline test in
  `tests/game/BotDispelOrders.cpp`.
- `_kits/soothe_enrage.dsl`: the victim, else an enemy within 10 yd (the reach of `nearby_enemies`). `103_feral.dsl` Soothe 2908 (Cat Form
  768 lifts its form restriction), `260_outlaw.dsl` Shiv 5938 in melee reach.
- `268_brewmaster.dsl`: outside a chained gather the `self_deadly` Fortifying Brew also asks for 50% health or a single deadly ability.
  Celestial Infusion, Purifying Brew and Black Ox Brew rows are unchanged: ours are drunk as often as the logged ones.
- The 50% was picked from ten rules (`replay-fortifying.txt`) and is not the clear best. With the dispels, 35% / 50% give 5 / 5 and 16 / 18 on
  dd-dn, and 13 / 16 and 14 / 19 on dj. 50% was kept because a gather's stand already uses it and because the replay decides at every
  hit, faster than a bot does. 35% is the first thing to try if a party run shows Fortifying Brew spent too early.

## The model

`sim.py` puts each tank's logged swings and spells through the merged Stagger, armor, brew, absorb and self-heal rules. The healer is the
logged heals plus 100k per second below 85% health. **That 100k is calibrated, not measured**: it is the value at which the reference lives.

| logged tank | logged brews: no extra heal / 50k / 100k | rotation's rules at 100k |
|---|---|---|
| reference, no death | several / 1 / 0 | 0 |
| second, died once (767 s, Frostfang pack; `ovk.py`) | several / 2 / 0 | 1 (727 s) |
| third, no death | 0 / 0 / 0 | 0 |

At 100k the model agrees with all three logs within one death. Under the 50% Fortifying Brew rule it kills the reference twice and the second
once, against none under "3 attackers, any health" (`replay-fortifying.txt`, last lines): the rule helps our tanks and not theirs.

## What is left

`left.txt`, `left-dj.txt`, after both changes with the healer in reach:
- dd-dn, 5: two gathers of 10 and 13 creatures (dd/3wd 307 s, dd/5xe 140 s) and three at The Hoardmonger (dd/5xd, dd/5xi, dd/5ye).
  `BotGatherCapacity` is i1903eu's.
- dj, 16: all at The Hoardmonger, with Spoiled Supplies 1234734 the largest source in most. 36 of dj's 41 logged deaths are a tank alone at that
  boss, the end of a wipe and not a mitigation fault; the boss belongs to i1903ev and i1903fc.
- The healer's distance costs 13 more deaths on dd-dn (5 against 18), 12 of them at the boss. i1903en's healer reach is in the merge, unmeasured.

## What this cannot show

- The replay keeps the logged swings. A tank that lives longer, a pack that dies later or a healer that moves are not modelled, nor are casts the
  Feral and Outlaw give up for Soothe and Shiv. The dispel is modelled as always in reach 1 s after the enrage (3 s gives the same count).
- The enrage in the archives comes with the archives' kill order. The Matriarch's swings in the replay are divided by their logged stack.
- "Before" casts Fortifying Brew at 3 attackers and any health, an approximation of the `self_deadly` row.
- An enemy's dispel is not logged: `BotDispelObs::OnDispel` records party members only. The casts and the Matriarch's swing size show it.

## Numbers for the later party run

With `ln -s <unpacked archive> /tmp/i1903fd/new.sqlite` and the scripts of this directory in `/tmp/i1903fd` (they read and write there):

| number | command | archives | retail |
|---|---|---|---|
| Soothe and Shiv casts a party | query below | 0 | 1-9 and 1-8 a run |
| Matriarch swings with an enrage | `run.sh collect.py new; run.sh mat.py` with `new` in its list: 1 less the share at ratio 1.0 | 58-64% | 9-14% |
| health and attackers at Fortifying Brew | `run.sh proj.py`, `run.sh plan_ref.py` with `new` in their lists | median 98%, 3 | 39-99%, 0-18 |
| tank deaths and their class | `run.sh deaths.py new` | 88 in 108 tanks | 0 in the reference |

```
sqlite3 -readonly new.sqlite "SELECT b.name, json_extract(payload,'$.spell'), count(*) FROM event e JOIN bot b ON b.guid=e.guid
 WHERE feature='rotation' AND type IN ('cast_verified','cast_unverified') AND json_extract(payload,'$.spell') IN (2908,5938) GROUP BY 1,2"
```

Checks: `checks.txt` (`checks.sh`).
