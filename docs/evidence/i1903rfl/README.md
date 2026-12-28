# Healing after a large hit, the 24 deaths a refill could have prevented, Chain Heal

Read from the event archives of the sets i1903zbf, i1903zbg and i1903zbh (42 keys, +22); seconds are key seconds of `../i1903top/topped.md`.

## The 24 deaths

| key | s | member | the healer in the last 6 s | the member and the others | cause |
|---|---|---|---|---|---|
| zbf ab | 531 | Warrior-Arms | Riptide on itself 0.4 s before Hearty Bellow; its next heal began 0.9 s after it and did not land | Impending Victory ready, not cast; no potion carried; Rallying Cry, Spirit Link and Healing Tide recovering | hand spent before the hit |
| zbg an | 417 | Warrior-Arms | Riptide 2.1 s before the hit, then Chain Heal (1.4 s, 14 %) on the member at 16 %; a Healing Wave broken; Spirit Link Totem ready | Impending Victory ready, thrown out of reach | instant spent before the hit |
| zbg aj | 520 | Shaman-Restoration | Healing Tide Totem before the hit, Riptide on itself after it, then a Healing Wave on a member at 66 % while itself at 17 % | Astral Shift and Spirit Link recovering | order of heals; no instant left |
| zbf ad | 1429 | Priest-Shadow | Healing Wave on a member at 100 %, two Riptides on itself, a trinket | Dispersion and Desperate Prayer recovering | choice of target |
| zbf ah | 1421 | Warrior-Arms | two Healing Waves on it, one on another at 77 %, Healing Stream Totem | Impending Victory ready at 32 to 50 %, kept back by `burner_first` while Mortal Strike was cast | own heal held back |
| zbh ad | 1514 | Warrior-Arms | Chain Heals on another, Riptide on it, Healing Wave on another at 30 % | Impending Victory ready 57 s | own heal held back |
| zbh ah | 1589 | Warrior-Arms | Chain Heal, Riptide and Healing Wave on it | Impending Victory ready 58 s, three strikes cast at 43 to 73 % | own heal held back |
| zbh al | 1024 | Rogue-Assassination | Unleash Life on itself, a broken cast, a dispel, Riptide on another | Spirit Link Totem ordered 1.6 s and cancelled uncast | group cooldown not cast |
| zbg al | 611 | Shaman-Restoration | Unleash Life and Riptide on itself, Healing Wave begun 0.3 s before the end | no answer ready | two Earth Bolts of 49 and 42 % |
| zbf af | 1079 | Druid-Feral | Chain Heal and Healing Wave on itself at 59 and 70 % while the member lost 88 % in 2.2 s | its defensives recovering | choice of target |
| zbf af | 1102 | Rogue-Outlaw | Riptide and two Healing Waves on it | all recovering | healing did not suffice |
| zbf af | 1111 | Monk-Brewmaster | heals refused for 2 s (`interference`: healer and tank parted by an aura) | Fortifying Brew absent | reach |
| zbg ab | 636 | Warrior-Arms | nothing for a bleed after the fight | Impending Victory needs an enemy | corrected in the base |
| zbg an | 646 | Monk-Brewmaster | Healing Wave, Riptide and Unleash Life on itself at 83 to 100 % while the tank fell from 90 to 26 % | Rallying Cry ready | the tank, 11 yd away, had no heal and no refusal row: not explained; the first death of a wipe |
| zbg an | 655, 656 | Shaman-Restoration, Rogue-Outlaw | no heal for 3.9 s (totems) | tank dead, pack loose | follows the death at 646 |
| zbg an | 1126 | Shaman-Restoration | Riptide, Unleash Life, Chain Heals on itself; Healing Tide Totem ready but kept for a later guard step (16.2 s after the stand) | Rallying Cry cast 6 s before, which held every other group cooldown | group cooldown held back |
| zbg an | 1137, 1138, 1143, 1144 | the other four | dead | Healing Tide and Spirit Link Totem ready | follow the death at 1126 |
| zbf am | 1308 | Paladin-Holy | Flash of Light on the tank pulled two creatures | | threat, corrected in the base |
| zbg aa | 705 | Shaman-Elemental | six instants, two of them on another at 77 and 80 % | Astral Shift recovering | healing did not suffice |
| zbg aa | 732 | Rogue-Subtlety | Holy Light on itself at 41 %, Divine Shield | Cloak of Shadows ready (Pulverize is physical) | the strike in the tomb |

## The Hoardmonger in set i1903zbi

| key | s | member | what the healer did | cause |
|---|---|---|---|---|
| am | 452 | Warrior-Arms | Flash of Light on it at 84 % (16 % taken in) 0.2 s before Hearty Bellow's 79 %, no second heal in the 1.0 s it still lived; Impending Victory ready | hand spent before the hit |
| aa | 415 | Warrior-Arms | filled to 100 % 1.1 s before the hit; Toxic Spores took 12 %, the bellow 89 % | the strike itself |
| ad | 491 | Priest-Shadow | from 33 % the bleed took 13 % a second for 6 s; Riptide on itself at 64 %, Unleash Life on another at 24 % | several members low at once |
| aa | 307 | Warrior-Arms | full before the end | 1234021, one hit of 100 % |

## The hand at known strikes (`hand.py`)

```
65 keys 12 strikes 239 a key 19.9 next cast after ms median 1116 p75 3026 p90 5928 last cast under 1.2 s before % 72
264 keys 26 strikes 407 a key 15.7 next cast after ms median 1089 p75 2725 p90 4724 last cast under 1.2 s before % 61
```

## Impending Victory ready, at 75 % or less, 20 % more lost in the next 4 s (`iv.py`, 38 keys with an Arms Warrior)

```
Counter({'ready, hurt and more coming': 824, 'not pressed': 565, 'not pressed though a strike was cast within 3 s': 506, 'iv': 475, 'pressed within 1.5 s': 155, 'pressed within 4 s': 104, 'keys': 38})
```

## Chain Heal of our Restoration Shamans, a minute (`ch.py`)

`bursts` are the Chain Heals that healed, pressed or free; `cast` the pressed ones.

```
780 min
('heals', 1064) 26724 34.26
('heals', 458357) 12927 16.57
('bursts', 1064) 5737 7.35
('bursts', 458357) 4323 5.54
('cast', 1064) 1926 2.47
```
