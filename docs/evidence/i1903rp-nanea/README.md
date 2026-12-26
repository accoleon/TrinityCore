# Loa Speaker Nanea: the Volatile Totems at +21

One wave of twelve parties at +21 on 445f9d39ee1, from the last gather before her with the cooldowns the logged groups had left (`set.stage`,
`readers/make_stage.py`): six of 24953478, two each of 23320902, 24460440 and `blood`. Two parties of 24953478 wiped and won the second try; the
first tries count.

| | asked | 24953478 | 23320902 | 24460440 | blood |
|---|---|---|---|---|---|
| totem life, median, wave / log | 1.33 | 1.07 | 1.22 | 0.99 | 0.95 |
| third totem | 1.33 | 1.04 | 1.27 | 0.89 | 0.93 |
| waves of Volatile Flames a fight | 1.33 | 2.20 | 2.00 | 1.15 | 1.14 |
| her fight | 1.25 | 1.17 | 1.17 | 1.35 | 0.89 |
| first tries won / without a death | 12 / 11 in all | 4 / 4 of 6 | 2 / 1 of 2 | 2 / 1 of 2 | 2 / 1 of 2 |

`tables/verdict.txt` has every fight, `tables/verdict-i1903rk.txt` the same reader on the wave before: 24953478 stood at 1.57 (median), 1.65 (third),
4.20 (waves), 1.38 (fight), two of four first tries won and none without a death.

## What made the group slow (i1903rk, keys 9 to 12)

- The orders were shared out one, one, one like those of `blood`; the damage after the first strike was 70k a second against 121k.
- Self-heals and area strikes while ordered on a totem (`readers/gcds.py`): the Enhancement Shaman spent 38 percent of that time on Healing Surge and Crash
  Lightning, the Arms Warrior 25 percent on Cleave and Impending Victory.
- A totem inside an Earthquake patch has no dry melee place: the order was accepted and refused again, 22 times in five totems.

## What changed, and whether it showed (`tables/changes.txt`)

- The tank with one other enemy is a hand in the share-out: 8 to 20 percent of the damage on the totems, 6 to 7 before.
- A totem without a dry melee place is no walk for a melee member: 4 refusals for reach in 24953478's fights, 22 before.
- `burner_first`: no Healing Surge of the shaman in her fights.
- `burning_enemy`: the Enhancement Shaman's Lightning Bolt and the Holy Paladin's Judgment and Holy Shock go to a totem; 6 percent by the healer, 1 before.
- `victim_takes_area`: Crash Lightning and Cleave only where the victim takes area damage.

## Why members still die (`tables/deaths-ready.txt`)

- Strikes a totem and shares of health are the logs' (`tables/volleys-*.txt`): three totems take 60 to 90 percent at the first strike, two more 40 percent 2.5 s
  later. Members that are not healed between die together (party 2 at 235.8 s, party 8 at 312.7 s, party 12 at 258.9 s).
- Nothing expects these strikes: `defensive_forecast` reports 20 percent or more ahead in 37 of the 1442 pairs of a report and a strike within 3 s after it.
  Aura Mastery is never cast in her fights in either wave; the log of 24953478 has it at 46 s, Astral Shift at 47 s, Cloak of Shadows at 21 s and Feint at 9, 41 and 76 s
  (`tables/logs-answers.txt`). Die by the Sword, Astral Shift, Cloak of Shadows and Aura Mastery stood ready at most deaths. Not changed here.
- Party 9: two Earthquakes land on one member at 252 s (63 and 38 percent), one and its patch at 317 s. Not changed here.
- A third summon comes at about 80 s: the logs of 24953478 and 23320902 end her before it (two summons), the wave has three. That is most of the
  difference in waves.

## Magma Totem at 84.4 s of i1903rk key 9

Searing Magma strikes one random member within 60 yd every 0.25 s, so there is no place in it to stand out of. The logs have up to six strikes on one member in 3 s
(`tables/logs-answers.txt`); five are within that.
