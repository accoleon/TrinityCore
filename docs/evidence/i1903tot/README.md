# Volatile Totems and Toxic Spores, Den of Nalorakk

Source: the event archive of set i1903zbi (14 keys) and the Warcraft Logs runs 24504698, 26218741, 27700909, 27915621.
Offline analysis only; the changes of this branch are not built and not played.

| finding | reading |
|---|---|
| Volatile Flames 1309931 agrees with the logs | first volley 2.5 s after the Volatile Totem cast ends, then every 2.5 s, every totem hits all five members at any range, 160-310k a hit |
| order of the casts agrees | Earthquake ends, Volatile Totem begins about 2 s later, the next Earthquake begins 1.7-4 s after the first or second volley |
| hits differ by totem life only | median to the last blow 3.8-6.1 s against 6.5-8.8 s in the logs (`mplus-compare waves`) |
| the walk that stalls | an, 1708.8-1711: the Arms Warrior alternates each tick between `strike_walk` (held, feet stopped) and `chase` (walk round); 13 yd in 2.4 s, then held 14 yd away |
| no Charge on the ordered walk | the walk's end is a point beside the totem, so `WalkAbilityApplies` answers `not_applicable` for Charge: 13 Heroic Leaps and 9 Charges in 38 waves |
| defensives spent at the appearance | without an order `BurnerDiesInMs` answered never: Die by the Sword at 0-6 s in all four copies of route 26218741, on cooldown at the later totems |
| Toxic Spores 1234846 is a stacking aura of a Rotten Mushroom touch, not ground | aa 402.3 and am 438.6: the Arms Warrior is ordered onto a mushroom with `lowest_pct` -23.9 and -5.5 |
| the cure counted for him went to another | aa: the one Cleanse before the Bellow at 409.1 to the tank; am: at 445.8 to the Rogue |
