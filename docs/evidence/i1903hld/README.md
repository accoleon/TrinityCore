# Deaths and healing of the +22 keys of Den of Nalorakk

Read from the bot-event databases of two sets of 14 keys: `zbi` (before "healers heal first") and `zbj` (with it), beside the logs
24504698, 26218741, 27700909 and 27915621. No server ran for this and the changes below are not measured. `readers/` holds the scripts
for the list of killing hits (`deaths.py DB`) and the group cooldowns (`ht.py`). The "killed" rows of a Blood Death Knight are
Purgatory, not deaths.

## Deaths of zbj

| key, second | member | what killed it |
|---|---|---|
| al 735, wipe | Guardian tank, then all | Bear Form entered again to end Glacial Tomb took eight stacks of Ironfur and Frenzied Regeneration off the tank with 17 creatures on it; 100 % to 0 in 0.5 s |
| aa 947 | Elemental | Harsh Winter 58 %, Rumbling Ward 34 %, Glacial Tomb 30 %; the healer stood outside the cloud, rooted until 0.9 s before |
| ai 910 | Subtlety | Harsh Winter 89 %, Glacial Tomb 38 %, the whole party in the cloud; Aura Mastery 1.9 s before |
| af 1036 | Arms | Cryo Surge 109 % in 1.6 s from two bearers beside each other |
| ag 874 | Havoc | Cryo Surge 60 %, Glacial Tomb 28 %, Harsh Winter 21 %; heals refused across the cloud's edge, Healing Tide Totem ready and not pressed (its guard step came 8 s later) |
| ag 1118 | Havoc | Vengeful Retreat to 46 yd off the centre of an arena of 30 yd, then Eye Beam there: Blizzard's Wrath 60 %, Frozen Tempest 46 % |
| ad 1477, ak 1441 | Shadow, Arms | waves of Volatile Flames, then Earthquake; Healing Tide Totem spent 80 to 90 s before |
| ak 1500 | Arms | Arc Lightning 110 %; the kick was ordered to the healer 50 yd away, who could not arrive |
| an 206 | Restoration Shaman | Razor Dive 131 % and two Earth Bolts |
| aj 1232 | Restoration Shaman | two Raging Squalls of 62 % in 0.5 s on a Rimeshatter circle |
| al 476 | Shadow | Toxic Spores 110 %, Hearty Bellow 77 % |
| al 1787, 1815 | Shadow | Volatile Flames after the key was given up |

## What the groups come from

- Bear Form entered again dropped Ironfur about 47 times in zbj, never in zbi.
- Vengeful Retreat from inside the Sentinel's arena landed past its rim 5 of 20 times in zbh, 7 of 24 in zbi, 7 of 18 in zbj.
- Planned Healing Tide Totems with every member at 85 % or more: 22 of 54 in zbh, 24 of 54 in zbi, 23 of 55 in zbj.
- Cryo Surge: half its damage falls on others than the bearer, nearly all of it in the first 1.5 s, before a dispel or a step.
- Kicks refused as out of range: 54 of 2462 orders, 25 of them with no other kick after.

## The rule "healers heal first" (zbi to zbj)

| | zbi | zbj |
|---|---|---|
| seconds with a member at 70-90 % in which the healer heals, Holy Paladin | 45 % | 61 % |
| the same, shamans | 59-62 % | 64-65 % |
| damage casts in them, Holy Paladin / shamans | 39 % / 11-12 % | 23 % / 8-9 % |
| falls under 25 %, finished keys | 76 (13 keys) | 64 (12 keys) |
| deaths, finished keys | 11 | 8 |
| deaths per fall | 14 % | 12.5 % |
| mana spent % a minute, log 26218741 (50.3) | 50.8 | 54.0 |
| mana spent % a minute, log 24504698 (44.2) | 59.3 | 58.1 |
| heals dropped | 52 | 45 |

One set each, so the differences in falls and deaths are within what two sets of one build may differ by. No harm shows.
