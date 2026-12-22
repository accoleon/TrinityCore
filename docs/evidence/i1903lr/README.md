# Den of Nalorakk: known differences from the seven logs, and the missing bot answers

The seven logs are those of `docs/evidence/i1903la`. No key was played on this build: the last column is what the next party run has to show.
"Console" means the final build's worldserver answered a console check (`console.txt`, two bots of `spells.stage`).

## Differences between our dungeon and the logs

| ability or behaviour | seven logs | ours before | correction | shows as |
|---|---|---|---|---|
| Resourceful Measures | 1235075 at the Bone Pile, first in all seven (16.9 to 24 s, 88 to 89 % health); 1235072 at the Meat Pile, 1235076 at the Mushroom Pile, once each a pull. All three are the same 1 s cast | 1235072 three times | each pile has its own id (`boss_the_hoardmonger.cpp`) | `enemy_cast` 1235075, 1235072, 1235076 once each a pull |
| Nanea's Lightning Bolt | next cast 3.64 s after a completed one's begin, 6.07 / 7.28 / 8.50 s after a kicked one's: steps of 1.214 s | a refused attempt lost 6 to 8.5 s | she looks every 1.214 s from the last begin (`enemy_recast.h`); Earthquake every 15.8 s, totem every 31 s from when they were due | intervals of 3.64, 6.07, 7.28 s |
| Winter's Shroud | the same steps, median 7.28 s when kicked | 6.2 s | the same grid. Part of the 6.2 s is our kick coming earlier in the cast, which stays | the same |
| Nanea's melee, 11.8 against 5.1 swings a minute | the first swing 2.0 s after a cast ends or is kicked, for every creature | the branch's `Spell::cancel` already resets the swing | none | swings a minute |
| Cryo Surge 1239871 | 63 applications, never the tank; first hit at once, then each second; 4 yd, 1 to 5 members; 56 ended by a dispel, median 1.1 s, longest 6.06 s | same target choice, tick, radius | none; a late dispel is the dispeller's | - |
| patrol pair 12195069 / 12195070 | one log fights it, first hits 27 to 35 yd from the path's south end. Mythic Dungeon Tools places both on our path side by side, without a patrol | path 24187600, 4 yd apart | none. **Its pace cannot be read from the logs**: they hold no position before a hit | - |
| the shelters stretch | every unit fought matches a spawn; standing units are first hit 0 to 1 yd from ours. 18 Frostfangs (13 in two), 8 Maulers, 2 Rumblers, 2 Revenants (4 in one), 2 Avatars (1 in one), 1 Squall | same | none | - |
| the three bosses' other abilities | - | casts a minute, first cast and interval inside 0.75 to 1.33 except those below | - | - |
| Bonespiked ticks, 6.6 a minute | players step into spikes | 1.6 | none, the bots walk round them | - |
| Frozen Tempest outside, Blizzard's Wrath, Frostspike's impact | hits depend on where players stand | outside 0.75 to 1.33 | none | - |
| Nalorakk's melee landed | - | outside: the tank's dodge | none | - |

Nalorakk's Slam, Maul and Echoes were left to the run that owns them. Hit sizes equal the client data (`i1903la`, sizes); damage per hit before
mitigation was not compared again, our archive holds amounts after armor and versatility.

## Bot answers

| behaviour | reference | ours before | correction | shows as |
|---|---|---|---|---|
| periodic damage after the fight | - | rows needed combat | `defend_periodic*`, the potion row, Restoration Shaman, Feral and Subtlety (Crimson Vial) answer out of combat too. `defend_deadly` keeps `in_combat`. Arms and Outlaw belong to another run and still need it | a defensive at a member with `in_combat` 0 and a lethal tick |
| tank 290 yd away, `no_sight_point` | - | a crossing hop begun before the stage teleport walked the tank back over the mountain; there every pack lay 160 to 300 yd below and was given up | a hop whose member was teleported over 40 yd away is dropped; creatures deeper below than the taunt reaches are skipped, not given up | `navlink cross` result `dropped`, why `elsewhere` |
| Vanish 1856 | 5 casts in 30 min, Shadowstrike 0.1 to 0.6 s later | no row; **and the cast ended its own stealth at once** | row on a lone boss between two Shadow Dances; `spell_custom_attr` 64 keeps the stealth; an attack no longer leaves Stealth 1784 behind; the Rogue takes its target back at once. Console, two bots at a dummy in map 2825: Shadowstrike verified 0.13 s after the cast | 1856, then 185438 |
| Capacitor Totem 192058 | 1 cast, at the first stand, 11 stunned | stop orders only | row on 8 or more stacked enemies. The totem's stun itself is `slice/i1903lg`'s | 192058 at a stand; more often than the log's one |
| Thunderstorm 51490 | 2 casts, two creatures each | no row | row when a creature strikes the hurt Shaman | 51490 with the Shaman under half health |
| Spiritwalker's Momentum 443425 | Spiritwalker's Grace lasts 19.0 s in all ten | no script, 15 s | script and `spell_proc`. Console: still up 18.0 s after the cast, gone at 19.5 s | the buff's length |
| Primordial Bond 1279819 | maximum health 1,042,000 to 1,198,300 for 30 s, two casts | Earth Elemental did nothing | 198103 summons and gives 381755. Console: 1,039,760 to 1,195,724. Row after Astral Shift | buff 381755 |
| Planned Execution 382508 | - | worked without the talent | Shadow Dance's effect 8 is 0 without it. Console with the talent: 10. The case without it was not run | - |
| Shroud of Concealment 114018 | on four members, not on the Rogue; ends member by member | party part applied by the data, never taken off | leaves a member out of its radius and ends with the Rogue's. Console: applied at 4 yd, gone at 57 yd. The end with the Rogue's was not seen apart from that | - |

## Not shown

The Vanish check cast the spell by command; the row itself was not reached. The new rows for Vanish, Thunderstorm, Earth Elemental and the out-of-combat answers were never chosen by a bot in a test; they need a
party in an instance or a lethal bleed. The dungeon scripts were built and booted, not fought.

## Checks

880 offline cases passed before the last change, in `BotAIFacing.cpp` (the Rogue takes its target back), which has no offline case (`FlurryStrikeRules.cpp`, not of this branch, compiles only with `Define.h` given on the command line in that
build). dslcheck-pool, dslcheck-siblings, dslview-kits, rotation-dsl-tree and `--verify-migrations` ok. `readers/` made the numbers.
