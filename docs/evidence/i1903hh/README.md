# i1903hh: The Hoardmonger at +24, five causes (item 1903)

Base `slice/i1903he` 631843c9cc0. Map 2825, boss 241812. Staging: `../i1903gh/den-key24.stage` (suffixes `na`..`nh`, `oa`..`oh`), then
`atboss-n.stage` / `atboss-o.stage`; each party was logged out after its first pull.

## The waves

| wave | build | kills | first death (median) | Hearty Bellow throws along the cone struck by spikes | Bonespiked health a party a minute |
|---|---|---|---|---|---|
| 1 | 173acfc39ec (fixes 1-3) | 3 of 8: 263, 269, 334 s | 215 s, boss 19 percent | 33 of 42, all throws 53 of 195 | 381k |
| 2 | e38cfa0d6e45 (and 4, 5) | 2 of 8: 272, 302 s | 203.5 s, boss 25.5 percent | 13 of 34, all throws 16 of 203 | 212k |

The goal (most parties kill in 237-296 s) is not met: two kills of wave 1 and one of wave 2 are inside the band. The two waves
do not separate the builds. They did not start from the same learned damage table: the slice guard refuses the write that restores
`bot_enemy_spell_damage`. Wave 1 started with no row for this boss's spells, wave 2 with the rows of wave 1.

## Causes and changes

1. `UpdateConeBossStand` runs only in a group under 10.
2. The boss schedules its next bellow as the cast begins. The plan lost the bellow in the air, counted own defensives for the next
   one and gave that one no row. `plan-replay.txt`: over the 16 recorded pulls no bellow stays uncovered while a cooldown is ready.
   Live, bellows 2, 3 and 5 have a raid cooldown in nearly every party; `bellow_cooldowns.py` measures from a fixed 40.1 s cycle, so a
   cast it lists 1-4 s late can be on time (party `na`: -0.7 and -0.9 s before the real hit). From bellow 6 on most parties have none
   ready: five raid cooldown uses are there for the first 210 s.
3. The Feral left Bear Form 0.02-0.3 s before the hit for a Rake, or its global cooldown went to a dispel. Wave 1: Bear Form on at 34
   of 45 bellows, an own defensive at 4 more (`wave1-feral.txt`).
4. Healer's totems fell at any time between bellows, potions 5-28 s after one. Wave 2: potions at a median of 1.2 s after the
   bellow against 7.1 s, 27 of 40 within 5 s against 15 of 36. The totems did not move (Healing Stream -1 to +2 s: 0.17 a bellow
   against 0.18): the row on a projected loss cast them 4 s ahead. That row waits too since the last commit; no wave has run on it.
   Healing received in the 3 s after a bellow did not rise (633k a member against 652k).
5. - Lost casts 20-34 s after a bellow are walks to Rotten Mushrooms (Outlaw 70 s of 75 s, Arms 58 s of 94 s over eight pulls), not
     `take_spot_behind`. Most of the Arms' other gaps there follow 446035, its Bladestorm channel: not lost casts. A damage dealer's soak now
     costs one stack more; its share of the soaks fell from 3.96 to 3.73 a minute, the casts a minute from 38.8 to 39.2 (Arms) and
     55.6 to 57 (Outlaw). The effect is small.
   - Bonespiked after a bellow: the tank's facing does not differ from the references. The spikes' cylinder reached 3 yd up, above the
     flight's top (2.6 yd); the references are struck in 1 of 8 throws along the cone. It reaches 1 yd now, an estimate: neither
     the logs nor the client data give the height. `UpdateThrowStand` moves a member whose flight would start or land in lasting ground.
   - The Outlaw's Pistol Shot count in the references holds Fan the Hammer's extra shots: about 62 casts a minute against our 57.

## Spoiled Supplies: 8 or 9 hits

`volleys.txt`: at +22 to +25, 18 of 20 casts hit 8 times and 2 hit 9; at +21, 3 of 5 hit 9. One of the three volleys strikes two
members, most often the first; the others three. The log keeps an immune hit (hit type 10, counted in the 8) and shows no throw as a
cast, so the ninth throw's target is not in it. The cause is not known; nothing was changed.

## What the next party run must show

- Healing Stream and Stormstream Totem at -1.2 to +2 s of the bellow, and more healing in the 3 s after it.
- Bellow 6 (209 s) and 7 with an own defensive on every member that has one: five of eight first deaths of wave 2 are bellows.
- Arms: Mortal Strike 10 a minute against the reference's 19 (`casts_by_second.py`). Not examined.
