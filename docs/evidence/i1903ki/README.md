# The Brewmaster guide against our server

Base `slice/i1903kk` 026c51b5bed. Raw archive: `RAW-WINDOWS.md`. The table of every spell and mechanic sentence: `table.md` (`make_table.py`).

## How the values were set
- Client data for amounts, SimulationCraft's midnight Monk module for rules, Warcraft Logs where neither holds a value or where the two differ:
  22 ranked +20 to +24 Den of Nalorakk Brewmasters (`brew_logs.py`) and 26 logs of the talents few players take (`talent_logs.py`).
- Outputs: `*-ref.txt`, `spheres-*.txt`, `shuffle-crane.txt`. Who takes which talent: `talent-share.txt`.

## What was wrong for our own tank
| mechanic | before | now | source |
|---|---|---|---|
| Shuffle | the longer of the two grants | grants add, at most 15 s | 197 of 199 logged ends predicted; the old rule predicts 2323 ends |
| Shuffle | Blackout Kick granted for every enemy struck | once a cast | same |
| Shuffle | Spinning Crane Kick granted none | 1 s a spin that deals damage | 6 of 6 ends that tell the rules apart |
| Healing Spheres | healed as they spawned | lie up to 30 s, at most five, taken within 1.15 yd, drawn by Spinning Crane Kick | 13 thousand logged spheres |
| Expel Harm | its own heal only | takes every sphere, Strength of Spirit raises them, deals exactly 10 % of all it healed | 282 logged casts |
| Spinning Crane Kick | full damage to any number | sqrt(5/N) beyond five | 0.55, 0.39, 0.27 attack power on 5, 10, 21 |

178173 heals a sphere that ran out; it is not Expel Harm's heal.

## Staged Brewmasters (`mkbrew.py`, `brew-builds.stage`: 11 builds, dummies of dungeon armor, `proof.py`, `ratios.py`)
Hits over attack power and Versatility; the logged players carry raid buffs ours do not (about 1.10 on every spell). `staged.txt`.

Wisdom of the Wall launches 9 charges (`brewmaster.check`); Chi Wave released 8 waves of eight in 105 s, damage and heal alternating.

## Six +24 parties to The Hoardmonger's pull, one wave a build (`wave.sh`, `waves.txt`, `shuffle-up.txt`, `survival-*.txt`, `audit-*.txt`)
| | base 026c51b5bed | d5d9e22993a, Expel Harm at 60 % | 50421ce4174, at 75 % |
|---|---|---|---|
| parties that reached the boss | 5 | 5 | 6 |
| seconds to it, median of those | 821 | 892 | 905 |
| deaths before it, six parties | 15 | 29 | 17 |
| tank deaths before it | 1 | 3 | 0 |
| Shuffle, share of combat seconds | 0.93 | 0.99 | 0.996 |
| Shuffle lapses in combat, median a tank | 79 | 3 | 3 |
| Expel Harms, six tanks | 0 | 2 | 5 |
| sphere healing a second | 9156 | 8038 | 7948 |
| health lost a second | 96130 | 100248 | 90228 |
| tank damage a second | 256212 | 259434 | 260574 |

The store of each wave was read at a different time: the base's and the last one's hold parties that fought on past the pull; the rows above end at it.
Shuffle is the one difference larger than the spread between parties. Deaths differ by whole wipes (the middle wave had three, the base one)
and six keys a side do not settle them. The base's spheres healed at once, so the lower sphere healing is expected: 38 % of ours run out,
9 % in the logs. The Chi Wave and Wisdom of the Wall commits after the waves touch talents our tank does not have.

## The guide's lists against ours
- The area list equals the DSL's order except Chi Burst, which sits lower in ours; no log or simulation read supports a move, so it stays.
- The guide fills with Spinning Crane Kick in area for Shado-Pan; ours keeps Tiger Palm. Guide only, unchanged.
- Purifying Brew: two charges, after a big hit and as the second recharges are rows already; 11.6 casts a minute in combat against the reference's 9.9.
- Changed rows: Exploding Keg on any count outside a gather (was three), Rushing Jade Wind (new), Expel Harm with four spheres at 75 % (was 50 % health alone).

## Checks
`brewmaster.check` passed 8 of 8 at 50421ce4174. At a8872557861 two lines fail for reasons of this stack, not of the build: its database still holds four
`spell_monk_chi_wave_release` rows of the migration's earlier text (a database that applies the file once never gets them), and the only bot staged there pressed no Expel Harm.

## Limits
- The speed at which Spinning Crane Kick draws spheres (2 yd a second) rests on eight standing casts that do not agree well.
- Fuel on the Fire's whirl is a fit: three passes, the later two half the time; logged one burn on a lone target, two in a pack.
- Awakening Spirit's tooltip names Stagger only; the logs show it also takes half of spell hits (239 of 299) and no swing (0 of 24).
- Expel Harm is pressed 0.19 times a minute in combat against the reference's 0.48.
- Mighty Stomp's knock-up is not checked. Scalding Brew, Fluidity of Motion and Fortifying Brew: Determination were not fought.
