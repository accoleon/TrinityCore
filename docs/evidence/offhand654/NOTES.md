# Item 654 - off hand and dual-wield flags

## Code
`BotCommands.cpp` `HandleBotsGearCommand` prints, right after the `Bot '<n>' gear (spec N)` header:
`hands: dual wield yes|no (advisor yes|no), titan grip yes|no` (`bot->CanDualWield()`, `sBotGearMgr->CanDualWield(bot, GetGearSpec(bot))`, `bot->CanTitanGrip()`).
`BotGearMgr::CanDualWield` moved from the private to the public section of `BotGearMgr.h`. No other behaviour change.

## Weapons (ItemSparse + Item via wowdb2; InventoryType 13, quality 2, RequiredLevel<=10, not unique, one main stat)
First pick (small ilvl 14-17): STR 2018 Skeletal Longsword, 6360 Steelscale Crushfish; AGI 886 Black Metal Shortsword, 920 Wicked Spiked Mace.
Finding: the level-10 gear pass equipped a conjured two-hander (Bots.log `Bot 'Furya' equipped TH_AXE (item 7958) in slot 15: score 42.55 > 5.64`, same for Armsa; Brewa kept staff 3661)
before/after the give; every low-ilvl one-hander then read `no free/eligible equipment slot` (bot in combat) or `not an upgrade` (Fury: 2H 29.88 vs one-hander 3.4-19.5).
Second pick, scaling items (RequiredLevel 0, ilvl 37-50): STR 81546 Cloudfall Sword, 81553 Crane Temple Blade, 84091, 84096; AGI 81557 Maw of Despair, 83755 Bearheart's Club, 155064 Wharf-Porter Cudgel, 155429.

## Slots 15/16 (DB after `.bots save`)
| bot | before | after |
|---|---|---|
| Brewa 268 | 15: 3661 staff, 16 empty | 15: 83755, 16: 155064 (`equipped MACE (item 83755) in slot 15: score 14.90 > 4.31`, `equipped MACE (item 155064) in slot 16: score 15.06 > 0.00`) |
| Furya 72 | 15: 7958 (two-hander), 16 empty | 15: 7958, 16: 6360 (`equipped MACE (item 6360) in slot 16: score 19.46 > 0.00`) |
| Armsa 71 (control) | 15: 7958 | 15: 7958, 16 empty; no `in slot 16` line |

Fury at level 10: every `.bots gear Furya` read at level 10 (`equipped: ... bot level 10`) gave `dual wield yes (advisor yes), titan grip no`; with the two-hander 7958 (score 29.88) in slot 15 every one-hander scored lower for slot 15 and slot 16 was not a candidate, so no off hand at level 10.
Titan's Grip (spell 46917: SpecializationSpells spec 72, SpellLevels BaseLevel 11) arrived at the level-11 ding (the bot quested on): Bots.log has `equipped MACE (item 6360) in slot 16: score 19.46 > 0.00` directly after the last `bot level 10` line and before the first `bot level 11` line, and the final `hands:` read says `titan grip yes`. So the Fury slot-16 one-hander is proven at level 11, next to a two-hander, through Titan's Grip; a Fury at level 10 holding two one-handers is not proven: the advisor compares a one-hander against the worn two-hander per slot (19.46 vs 29.88), not a pair of one-handers (19.46 + 18.40) against the two-hander.
Furya's level-10 weapon provisioning conjured the Arms 2H (`role its own spec (spec arms ...) 1 item(s) conjured`) because `.character level` runs before `.bots spec 72`.

## Flag table (observed `hands:` vs oracle: SpellEffect.Effect=40 spell, who learns it)
| bot | observed dual wield / titan grip | expected | spell |
|---|---|---|---|
| Furynine (warrior level 9, `.bots spec 72` answered "cannot take specialization 'fury'") pre-spec 100001 | no / no | no | 231842 is spec 72 only |
| Brewa 268 L10 | yes / no | yes | 124146 (SpecializationSpells 268, 269) |
| Furya 72 L10 / L11 | yes / no at 10, yes / yes at 11 | yes; titan grip from 11 | 231842 (spec 72); titan grip 46917 (spec 72, BaseLevel 11) |
| Armsa 71 L10 | no / no | no | none |
| Frostdk 251 | yes / no | yes | 674 (spec 251) |
| Blooddk 250 | no / no | no | none |
| Unholydk 252 | no / no | no | none |
| Balan 102 | no / no | no | none |
| Restod 105 | no / no | no | none |
| Rogua L1 (pre-spec 100004) | yes / no | yes | 674 on skill line 118; SkillRaceClassInfo 131 gives skill 118 to hunter and rogue at level 1 (ClassMask 16396) |
| Magea / Warlka L1 | no / no | no | none |
Note: 674's SkillLineAbility mask lists the warrior, yet a warrior (Furynine, Armsa) reads no; the SkillLineAbility row is an acquire-method-2 row (not a level-1 grant), and SkillRaceClassInfo gives skill 118 (rows 131, 883, 913, 1661: hunter, rogue, shaman, death knight, demon hunter) but not the warrior, so the warrior flag is spec-driven (231842). No disagreement observed.
Other Effect=40 spells found: 29651, 42459, 86629 (spec 263), 114355, 120553, 132788, 296087, 323486, 340498, 341597, 447385, 1230939, 1235162, 1270186, 1277760 (spec 255), plus non-dual-wield effects (Flurry, etc.).

## Acceptance
Done-when 1 pass, 2 Brewmaster pass at level 10; Fury pass only at level 11 through Titan's Grip, not at level 10 (see Fury at level 10), 3 pass, 4 pass, 5 pass. `accept.check`: 7 passed, 0 failed.
