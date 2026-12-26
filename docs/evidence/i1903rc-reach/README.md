# Den of Nalorakk +20: members out of their healer's reach

The wave ran on worldserver revision 342154d61aa4: six keys of route 23320902 from the entrance and six of `blood` from pull 25 (`set.stage`), each to second 620 of its clock. The healer's walk back to a dying member (`BotHealerReach::GoesOnTheWay`) was written after the wave, from its first death, and has not been played.

| check | bar | wave |
|---|---|---|
| member samples in combat beyond 40 yd | 2.45 % (logs 1.84 % x 1.33) | 2.22 % |
| first deaths out of reach | 0 | 2 (key 1, second 163, 47 to 61 yd; key 12, second 436, up to 44 yd after a knock back of the healer) |
| heals under 60 % cut with less than 1 s left | 0 | 0 of 17 cuts |
| keys without a death | 10 of 12 | 8 of 12, 5 deaths |
| damage of each spec | -3 % | not met: Arms -7.3 % (23320902) and -6.3 % (`blood`), Guardian -4.1 %, Blood -13.4 %, Elemental -6.5 % |

The `blood` stretch is no equal comparison: the staged parties start at pull 25 with the cooldowns of another set's pull 28, the older sets come to it in the course of a key. Older keys of one spec differ by a standard deviation of 9 to 21 %.
Several bots had no food aura when compared with their logged player (`verify.txt` beside the archive).

| file | what it holds | made by |
|---|---|---|
| `tables/logs.txt`, `logs-places.txt` | 17 logged keys: distance to the healer, spells beyond 40 yd, by place, deaths, the healer's casts round its arrival in a shelter | `readers/logs.py`, `logplaces.py` |
| `tables/spells-before.txt`, `spells-wave.txt` | every spell beyond 40 yd by the order before it | `readers/spells.py` |
| `tables/cancels-before.txt`, `cancels-wave.txt` | heals cut at a hazard, shelter orders that come too late, orders a cycle | `readers/cancels.py` |
| `tables/deaths-wave.txt`, `deaths-at.txt` | the deaths, the healer's distance, what stood ready | `readers/deathlist.py`, `deathsat.py` |
| `tables/reach-wave.txt` | first deaths with the member beyond 40 yd in three of its last four seconds | a reader outside the tree |
| `tables/damage.txt` | damage a combat second by spec beside older sets | `readers/damage.py` |
| `parties.stage`, `set.stage` | the two parties, and six of each | `readers/parties.py` |

`logs.txt` counts "died 0" from the damage rows; the death events (`logs-places.txt`) hold 12 deaths, none beyond 40 yd from the healer, one with an unknown distance. In `spells-*.txt` the order named is the newest one before the spell, not a proven cause.
Not seen in the wave: a heal finished by `FinishesHeal`, a walk ended by `EndSlowedLeg`.
