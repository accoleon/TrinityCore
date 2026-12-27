# Elemental Shaman: every talent and passive against the client data, SimulationCraft and the log

Reference log `VqtQ1w4mBkYLD68A#29` (+21 Den of Nalorakk, Elemental Shaman, Farseer). `whole` = each effect does in the core what the
client data and the tooltip say; `corrected` = changed on this branch; `no content` = nothing to do for this build. "e6" is effect 6,
"mask" the class mask, "label" the spell label a modifier names. Many "matches no spell" findings of `talent-audit` name a spell the
player does not *know* but casts, applies or summons: the effect works, because the core matches the modifier at the cast.

| spell | promised | core | verdict |
|---|---|---|---|
| 321076, 321077, 321078, 321079 covenants | empty dummies | nothing | no content |
| 455630 Surging Totem | Totemic modifiers | label and mask modifiers of Totemic spells only | no content (other hero tree) |
| 443418 Elemental Reverb | Lava Burst +1 charge, +10 % damage | e0 max charges, e1 mask reaches 285452 and the Overload 285466 | whole |
| 443442 Natural Harmony | Nature's Guardian -15 s, heals 25 % more | e0/e2 by label on 445698/30884; the heal reads the raised effect | whole |
| 443448 Primordial Capacity | maximum Maelstrom +25 | e0 MOD_MAX_POWER (100 + 50 + 25 = 175, as logged) | whole |
| 448861 / 443454 Ancestral Swiftness | next spell instant and free, +10 %, an Ancestor | modifiers; e5's mask holds only Healing Surge and Chain Heal, so no damage bonus by the data; Ancestor by script | whole |
| 1270446 Ancestral Influence | Intellect +1 % per Ancestor | label 5923 is on 447244 (Call of the Ancestors), whose stacks follow the Ancestors | whole |
| 137040 Elemental Shaman | damage factors, Chain Lightning +2 targets, pets and summons -10 %, Ancestor spells -20 % | every mask and label checked against the spells cast; e6 (label 2389) doubles Elemental Blast's stat buffs | whole |
| 343725 Maelstrom | the gain of each ability | e2 Lava Burst 8, e3 Overload 3, e10 Flame Shock 3, e13 Voltaic Blaze 6, e6 Inundate 8; e0, e1, e4, e5 by script (Lightning Bolt 6/2, Chain Lightning 2/1 a target) | **corrected**: table below |
| 462106, 462107, 1231772 | display and PvP modifiers | no handler | no content in PvE |
| 51514 Hex | polymorph | core auras; Inundate counts it | whole |
| 60188 Elemental Fury | critical strikes deal 250 %, more with Primordial Fury | critical damage modifier for the shaman; the Ancestors take it by script | whole; the summons lacked the shaman's critical strike damage auras, **corrected** |
| 192058, 383013 Capacitor, Poison Cleansing Totem | totem | summon with its own spell | whole, no damage |
| 381647 Planes Traveler | cooldowns | modifiers | whole |
| 381655 Nature's Fury | critical chance +2 % a rank | mask reaches Lightning Bolt, Chain Lightning, Flame Shock, Elemental Blast and Overloads | whole |
| 381689 Brimming with Life | Stamina; Reincarnation recovers faster at full health | Stamina; e1's label 5951 | Stamina whole; the Reincarnation part not checked in play (no damage) |
| 382886 Fire and Ice | Fire and Frost +3 % | masks reach Lava Burst, Flame Shock, Elemental Blast; label 2379 is on Meteor, Fire Blast and Immolate. The Lava Burst Overload carries no matching bit | whole by the data |
| 462796 Enhanced Imbues | imbue effects +30 % | e0, e3, e4 raise label 3931, which is on 382028 | **corrected** with Flametongue Weapon: 5 % becomes 6.5 % |
| 462817 Jet Stream | Wind Rush Totem | label and script | whole |
| 468626 Earthshatter | Earthquake, Earth Shock +8 %; Elemental Blast's buffs +25 % | mask reaches 77478 and 298765, label 2389 is on 118522, 173183, 173184 | whole |
| 1217622 Therazane's Resilience | Earth and Water Shield | modifiers | whole |
| 1270350 Instinctive Imbuements | Lightning Shield: Intellect +3 %, applies the imbues | modifier; script spell_sha_instinctive_imbuements | whole |
| 123831, 137038, 318044, 86108, 162699, 187828 | block, class and armor passives | core handlers | whole |
| 443447 Maelstrom Supremacy | Elemental Blast, Earthquake +25 % | mask, Overloads too | whole |
| 1270447 Windspeaker | Lava Burst cast -10 % | modifier | whole |
| 370, 51886, 57994 | dispels, interrupt | core | whole |
| 58875, 108271, 192077, 192088, 381650 | movement, defence | core | whole |
| 16166 Master of the Elements | next Nature spell +15 % | proc row, script mask; Earthquake holds it for its ticks | whole |
| 333919 Echo of the Elements | +1 charge | core | whole |
| 378193 Primordial Fury | raises Elemental Fury | modifier of 60188 | whole |
| 378266 Flames of the Cauldron | Flame Shock ticks 13 % faster | modifier | whole |
| 381707 Swelling Maelstrom | maximum +50, spenders +5 % | core, mask with Overloads | whole |
| 381936 Flash of Lightning | critical chance +10 % | mask with Overloads | whole |
| 382032 Echo Chamber | Overload damage +25 % | modifier of the mastery's e1 | whole |
| 462440, 462695 First Ascendant, Storm Frenzy | cooldown, cast time | modifiers | whole |
| 1258895 Elemental Resonance | +3 % | mask of every damage spell, Stormfury too | whole |
| 1258899 Tectonic Collapse | spenders +20 % | mask with Overloads | whole |
| 1259047 Inferno Arc | Nature spells +10 % on a Flame Shocked target | e0 raises Flame Shock's e4 (damage from caster), which the core applies; a script applied it again | **corrected**: 1.21 to 1.10 |
| 1269215 Crackling Fury | Voltaic Blaze +50 %, -3 s | label modifiers | whole |
| 1269360, 1269364, 1270375 | haste, Intellect, mastery | core | whole |
| 20608 Reincarnation | self resurrection | Player.cpp | whole |
| 51505 Lava Burst | Maelstrom 8, always critical on Flame Shock, damage by critical chance | script; the copies gave no Maelstrom | **corrected** |
| 443450, 443423, 443445, 443446, 443451 the Ancestors | called, copies, depart with Elemental Blast | scripts; count and hits a minute as logged | whole; critical damage **corrected** |
| 454009 Tempest | Stormbringer | script | no content (other hero tree) |
| 443425 Spiritwalker's Momentum | lengthens Spiritwalker's Grace | script | whole |
| 1270450 Mystic Knowledge | Lava Surge chance +20 % | read by the Lava Surge script | whole |
| 77756 Lava Surge | chance on a Flame Shock tick | script: no proc for 6 normalized ticks, then a rising chance; 4.9 a minute against 5.3 | whole (SimulationCraft's curve differs, the rate does not) |
| 168534 Mastery: Elemental Overload | chance, share | script; an Overload is 0.34 of its Lava Burst (log 0.35) | whole |
| 378776 Inundate | 8 Maelstrom | script | whole |
| 974, 1064, 30884, 383010 heals and shields | - | scripts | whole, no damage |
| 61882 Earthquake | 6 ticks, Overloads by Mountains Will Fall | script; 6.7 volleys a cast against 6.8, Overload volleys 1.38 against 1.33 a volley | whole; fewer targets a volley (7.2 against 9.0) is the pull, not the spell |
| 79206 Spiritwalker's Grace | cast while moving | core | whole |
| 114050 Ascendance | Flame Shock and a half Lava Burst at 6 enemies, one more Overload, Overloads +30 % | scripts; Fire Elemental by Call of Fire 378255 | **corrected** (Maelstrom) |
| 117013 Primal Elementalist | primal elementals +80 % | npc script | whole |
| 117014 Elemental Blast | damage, a stat buff | script | whole |
| 188443 Chain Lightning | 5 targets, 2 Maelstrom each | script | whole |
| 191634 Stormkeeper, 191717 Fury of the Storms | 2 stacks, Storm Elemental | scripts | whole; the elemental's critical damage **corrected** |
| 196840, 198103, 260878, 355630, 378081, 1279819 | utility | scripts | whole, no damage |
| 318038 Flametongue Weapon | Elemental: Fire damage +5 % (382028); Enhancement: damage on attacks | only the attack damage, for every specialization | **corrected** |
| 381726 Mountains Will Fall | spenders overload | script | whole |
| 462862 Lightning Capacitor | Nature +% with Lightning Shield | script | whole |
| 470057 Voltaic Blaze | Nature damage, Flame Shock, 6 Maelstrom | script; its Flame Shocks gave Maelstrom | **corrected** |
| 1259471 Purging Flames | Lava Burst +10 %, 5 copies at 80 % with less Maelstrom | script; the copies gave none | **corrected** |
| 1270064 Feedback Loop | 25 % one more Overload | script | whole |
| 1296625, 1296626 tier set | spenders +25 %; Flowing Elements 1300219, free spender 1300222 | modifiers, scripts | whole |

## Maelstrom by source in the log (24.5 minutes)

| source | gain |
|---|---|
| Lava Burst 51505 | 259 times 8 (200 casts and the Lava Bursts of Ascendance), 289 times 2 (the copies of Purging Flames) |
| Lava Burst Overload 285466 | 748 times 3 |
| Chain Lightning 195897, Overload 218558 | 180 casts at 2 a target, 441 at 1 a target |
| Lightning Bolt 214815, Overload 214816 | 104 times 6, 136 times 2 |
| Voltaic Blaze 470057 | 116 times 6 |
| Inundate 378777 | 28 times 8 |
| Frost Shock | 7 times 3 |
| Flame Shock 188389 | none, though Voltaic Blaze and Ascendance applied it 486 times |

## Check: eight copies of the logged party, +21, seconds 0 to 480 of the key

`mplus-run play i1903zt --dungeon den-of-nalorakk --refs 22980036 --levels 21x8 --until 480`, with `Bot.Debug.SpellHits = 1`; before:
the 14 parties of set i1903yx over the same seconds. `audit-0-480-old.txt`, `audit-0-480-new.txt`: the tables of
`mplus-compare audit --window 0-480`.

Maelstrom events a party in the 480 s:

| source | log | ours |
|---|---|---|
| 51505 Lava Burst and its copies | 178 | 180 |
| 285466 Lava Burst Overload | 235 | 256 |
| 195897 Chain Lightning | 54 | 53 |
| 218558 Chain Lightning Overload | 147 | 148 |
| 214815 / 214816 Lightning Bolt, Overload | 35 / 45 | 35 / 43 |
| 470057 Voltaic Blaze | 36 | 39 |
| 378777 Inundate | 8 | 9 |
| 188389 Flame Shock | 0 | 0 |

The gain is the log's. What is left of Elemental Blast's 2.5 casts a minute against 5.1 is the choice between it (90) and Earthquake (60).

Damage per hit, ours to the log (critical strikes included):

| ability | before | after |
|---|---|---|
| Lava Burst 285452 | 0.89 | 0.93 |
| Lava Burst Overload 285466 | 0.88 | 0.91 |
| Flame Shock 188389 | 0.89 | 0.95 |
| Lava Burst of the Ancestors 447419 | 0.94 | 0.99 |
| Chain Lightning of the Ancestors 447425 | 0.91 | 0.94 |
| Fire Blast 57984 | 0.97 | 1.04 |
| Stormfury 269005 | 0.97 | 1.01 |
| Chain Lightning 188443 | 1.04 | 0.97 |
| Chain Lightning Overload 45297 | 0.99 | 0.94 |
| Lightning Bolt 188196 | 1.03 | 0.97 |
| Earthquake 77478 | 0.97 | 0.92 |
| Elemental Blast 117014 | 1.04 | 1.04 (75 casts; critical chance differs) |

Exact ratios:

| quantity | log | before | after |
|---|---|---|---|
| damage to a Flame Shocked target / one without, Chain Lightning | 1.10 | 1.21 | 1.10 |
| critical / plain hit, Stormfury | 2.165 | 2.04 | 2.166 |
| critical / plain hit, Fire Blast | 2.165 | 2.06 | 2.18 |
| critical / plain hit, the Ancestors' Chain Lightning | 3.237 or 3.302 | 3.108 | 3.298 |
| critical / plain hit, Meteor | 2.165 | 2.05 | 2.169 (2.04 before the core change of `Spell.cpp`) |
| critical / plain hit, Wind Gust | 2.165 | 2.04 | 2.165 (2.02 before it) |

Meteor and Wind Gust travel: the hook that raises a critical strike runs before the core had told the spell that the hit was one. The last
two rows come from a second stretch of six parties to second 200 on the build with that change.
Immolate's ticks keep the elemental's own critical strike damage (0.2 % of the shaman's damage).
