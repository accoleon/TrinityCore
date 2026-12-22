# The Hoardmonger 241812 at +24, planned as a whole fight (offline)

No party was staged. Everything here is computed from 11 cached Warcraft Logs kills (+14 to +25, five of them +21 to +25), the archived +24 pulls
of item 1903 (`RAW-WINDOWS.md`) and the code of this branch.

## Schedule (`schedule.py`, `schedule.txt`)

Retail runs one cycle from each Spoiled Supplies 1234233: the bellow's cast begins 15.8 s after it, the slam's 27.5 s, the next Spoiled Supplies
comes at 40.1 s. A pile holds the boss until 3.5 s after the pile cast began; a late bellow or slam goes back to its place in the cycle, a late
Spoiled Supplies moves the whole cycle. The script repeated each ability 40 s after its own last cast, so every pile pushed the bellow and the slam later.
Against five kills of +21 to +25, each at its own boss health curve:

| ability | median difference before | now | largest before | now |
|---|---|---|---|---|
| bellow | 2.6 s | 0.8 s | +6.9 s | -7.3 s |
| slam | 3.3 s | 0.8 s | +8.1 s | -9.8 s |
| Spoiled Supplies | 2.0 s | 0.3 s | -9.0 s | -7.3 s |
| Resourceful Measures | 1.3 s | 0.8 s | -4.4 s | -4.4 s |

The largest differences now are all of 26582959, whose Spoiled Supplies waited twice for a pile that our replay places just beside it.
At 26582959's health curve ours lands bellows at 8.9, 49.0, 89.2, 129.2, 169.3, 209.4 s and casts Spoiled Supplies at 30.3, 70.4, 110.5, 150.6, 190.7, 230.8 s.
The comparison runs a Python copy of the script's clock; the C++ was built and booted, not fought.

Sizes and targets at +24 agree with retail (unmitigated, from i1903ev): bellow 1241k and 10 ticks of 219k, throw 732k, Toxic Spores 148k a tick, Bonespiked 148k.
Each wave throws at three of the five members, drawn independently (`targets.py`: 25 retail channels, members hit 0/1/2/3 times 8/30/35/26%, independent
draws 6/29/43/22%). Nothing in the logs shows our damage too high.
Rotten Supplies 1297699 in the logs (about 300k, one member) is cast by the trash mob 241813 pulled along, not by the boss.

## Piles (`piles.py`, `pile_margin.py`)

Retail takes the nearest unused pile, 33 of 33: bone, meat, mushroom in 4 of 5 kills of +21 to +25 and in 6 of 6 below. This differs from the Method guide (meat
first); the logs are followed. From the slam spot the margin is 1.4 yd (bone over meat) and then 0.7 yd (meat over mushroom), so the order is not robust.
Where our living tank stood, second by second: at the first pile bone 89%, meat 6%, mushroom 5% (margin under 3 yd in 54% of the seconds); at the second meat
71%, mushroom 29% (under 3 yd in 30%). A mushroom pile taken second gives two mushrooms a tick for 70 s more. `tank_at` spots that give 6 and 9 yd of
margin, for the run that brings the rule in: (4253, -5249) from 100 to 90%, (4258, -5237) from 90 to 70%, none after.

## Mushrooms (`ours_soaks.py`, `mushroom_capacity.py`, `ours_soak_hits.py`)

- Five alive: 96 of 97 touched. The one burst (pull 38, 31.3 s) had its soaker refused for range 1.1 s before the end. All others came after deaths or outside a pull.
- Two a tick after the Mushroom Pile: never reached by our pulls. In a simulation of the soak rule a mushroom waits at most 8.7 s with five, four or three
  members alive; up to 3.1 to 4.4 touches fall on one member.
- On 293 soaks the four members other than the tank took 16 Bonespikes (148k each) between order and touch. The walk to a mushroom does not go round Bonespikes; left as it is,
  because a walk that does so also stops short of a mushroom lying in one, and a burst costs more. No soak overlaps a slam in the new cycle.
- At the touch the soaker stands 29 yd (median) from the healer, 50 yd at the 95th percentile; heals reach 40.
- Who takes Toxic Spores: the tank takes the largest share in each of the five kills of +21 to +25 (149 of 346 ticks); ours gave it 1 of 96 mushrooms.

## Hearty Bellow's knockback (`knockback.py`)

Comes from the spell's own data (effect 98). Ours throws 20 to 22 yd, retail median 17, 90th percentile 20. Melee stand within 8 yd of their place again after 0.7 to 3.4 s; the healer
does not return to its old place within 8 s (two cases, no harm seen). Few cases: four pulls of ours reached one.

## Cooldown budget

| bellow | 26582959 | ours by the rules |
|---|---|---|
| 1 (9 s) | Barkskin, Die by the Sword, Feint, Astral Shift | the same; no raid cooldown, met at full health |
| 2 (49 s) | Survival Instincts, Defensive Stance, Feint, Rallying Cry, Healing Tide Totem | the same |
| 3 (89 s) | Bear Form, Defensive Stance, Feint | Barkskin, Defensive Stance, Feint, Spirit Link Totem |
| 4 (129 s) | Bear Form and Frenzied Regeneration, Die by the Sword, Feint, Spirit Link Totem | the same, Astral Shift for Spirit Link Totem |
| 5 (169 s) | Bear Form and Frenzied Regeneration, Defensive Stance, Feint, Astral Shift | Barkskin, Defensive Stance, Feint: **no raid cooldown and nothing for the healer** |
| 6 (209 s) | Bear Form and Frenzied Regeneration, Defensive Stance, Feint, Healing Tide Totem, health potions | Bear Form and Frenzied Regeneration, Defensive Stance, Feint; **Healing Tide Totem is 8 s short of its recovery** |

The reference has no defensive on its healer at bellows 2, 3, 4 and 6 either (41, 25, 30 and 18% left right after the hit).
Recoveries used: Barkskin 60, Survival Instincts 180, Die by the Sword 120, Astral Shift 120, Healing Tide Totem 168 (from the reference's casts), Rallying Cry 180, Spirit Link
Totem 180, Spell Reflection 25, Frenzied Regeneration 36 s. Used too early in the archived pulls (before `defensive_held`): Survival Instincts at the first bellow, 26 of 27. The raid cooldowns of ours are the plan's rule (two at the second bellow, one at each later
one that finds one ready), worked out by hand here, not read from a run.

## Changes and what each does in the replay

Members lost by 237 s in 1000 replays, and the median first death:

| rules | lost | first death |
|---|---|---|
| before | 1000 | 80 s |
| a last defensive kept while more than 25% is left | 1000 | 78 s |
| Bear Form and Frenzied Regeneration at a bellow with no defensive | 995 | 79 s |
| Bear Form at Spoiled Supplies ahead of Survival Instincts | 987 | 138 s |
| the tank on two of five mushrooms (**this branch**) | **852** | **157 s** |
| with 1.25 ticks of Toxic Spores a mushroom, as the reference has (ours 3) | 653 | 157 s |
| and the reference's healing | 328 | 157 s |

Tried and rejected: Spell Reflection (retail takes 8 hits a channel with it, 9 without: `reflect.txt`) saved for the first throw loses 899 to 903 against 852 to 868 (three seeds).
The hold rule alone changes nothing measurable; it matters by keeping Survival Instincts for bellow 2 once Bear Form answers Spoiled Supplies.

## The replay does not show a kill, and its model check fails

- **Model check.** With 26582959's own damage events, casts and healing a member is lost in **602 of 1000** replays although the kill lost nobody. 592 of them are the Restoration Shaman, 481 at
  the last bellow, where the log leaves it 18% and the replay's median is 13%. Up to 177 s only 23 of 1000 are lost, and the health of Feral, Arms and Outlaw after each bellow is within
  about 15 points of the log. The replay is therefore too harsh on the healer late in the fight; it is good for comparing rules, not for a kill probability.
- With the targets drawn again even the reference loses a member in 586 of 1000.
- By this replay our party does not yet live to 237 s. The most dangerous moment is the first Spoiled Supplies after the Mushroom Pile, 151 to 158 s.

Assumptions: four members (the tank is left out, its damage is the boss's melee); health with Ancestral Vigor and the loss shares measured on 26582959; healing by a member's own missing
health (`heal_need.py`), with random swings (coefficient of variation 0.45, two seconds long); targets drawn as above; Toxic Spores 3 ticks a touch; one health potion of 480k under 30%; a dead healer
leaves a third of the healing; one Bonespike hit on the group each 25 s. The defensive factors are the ratios seen in the log. The share of mushrooms the tank takes (38%) is assumed.

## For the healer run (i1903es)

- By missing health our raw healing is not behind up to 45% missing (`heal-need.txt`: 497 against 441k/s at 15%, 584 against 616 at 30%); it is behind above 45% missing (583 against 697), and on one
  member missing 60% or more it is 202 against 274k/s. Ours are first 45 to 90 s of pulls, the reference a whole fight.
- Toxic Spores runs 3 ticks a touch against about 1.25. The reference casts Poison Cleansing Totem at 34 and 164 s (Spoiled Supplies 1 and 4); its Feral and Brewmaster dispel too.
- After bellow 5 the healer has no defensive of its own: Astral Shift is back only every third bellow.

## What the later party run can check

Bellow cast starts 40.1 s apart and 15.8 s after Spoiled Supplies: `observe <slice> logs --grep 'Hoardmonger.*(Bellow|Slam|Spoiled Supplies)'` (`scripts.nalorakk`, INFO). On its archived events:
`ours_soaks.py DB:RUN` (soaker shares: the tank about 40%), `knockback.py DB:RUN`, `targets.py kills.json DB:RUN`, `pile_margin.py DB:RUN`; Bear Form 5487 and Frenzied Regeneration 22842 in the
Feral's casts within 1.4 s before a hit; Survival Instincts at bellow 2, not at the first Spoiled Supplies.

`kills.json` is `uv run --with click --with rich --with zstandard python ../i1903ev/refkills.py kills.json 14`; `heal.json` is `heal_events.py`; `replay.py` needs `uv run --with numpy`.
