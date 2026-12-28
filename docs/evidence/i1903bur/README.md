# i1903bur: boss openers, Caustic Spatter, the Outlaw Rogue in the valley

Offline reads of the sets i1903zbb-set22 and i1903zbc-set22 against the logs 24504698, 26218741, 27700909 and 27915621. No server ran.

## Caustic Spatter (log 27915621 against zbc, matched splash by splash)

Share of the damage events on the creature with 421976 that a splash of 20 percent follows (at most 200 ms later, others near):

| ability | log | ours (three keys) |
|---|---|---|
| Deadly Poison 113780 | 1202/1436 | 890/1117, 783/996, 985/1236 |
| Envenom 32645 | 206/223 | 194/215, 161/186, 194/225 |
| Hunt Them Down 457193 | 977/1306 | 154/887, 102/709, 144/871 (median share 0.78: chance matches) |
| Deathstalker's Mark 457157 | 149/181 | 2/122, 1/108, 0/126 |
| Implacable Strikes 1265794 | 65/70 | 0/70, 1/69, 1/69 |

`SpellMgr` generates a proc entry for an aura without a `spell_proc` row and takes the class mask of every trigger-type effect as its filter;
421976 EFFECT_2 (aura 271) names the spells it strengthens. The refused splashes are worth 9.9k to 11.7k a combat second.

## Garrote and Rupture presses on a target without the bleed while three or more others carry it (5+ creatures struck)

| | log | ours |
|---|---|---|
| Garrote | 1 | 21, 17, 17 |
| Rupture | 0 | 15, 10, 14 |

Presses a minute at 9+ creatures: Garrote 2.3 / 6.1-6.9, Rupture 2.5 / 3.5-4.2, Envenom 21.7 / 16.6-18.8.

## The valley of log 26218741 (chain 20150)

`walk_plan` order in all eight keys: `12195090+1,12195019+2,12195015+2,12195013+5,12195014`; the log strikes 12195014 second. The members' follow is held by
12195014 (`follow_held`) in all eight keys, 22 to 47 yd behind the tank. Chain 18160 (log 27915621) has the same hold in five of six keys.
Walk over the legs, logged order / the stand's pack last: 20150 340/321 yd, 18160 348/348, 17140 347/336, 20210 372/316 (stays last).
