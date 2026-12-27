# Blood Death Knight (San'layn): every spell of the build

"Whole": each effect the tooltip and DB2 promise has a core handler or a script that does it. "Was/now": corrected on this branch.

| spell | name | tool | promised | done by our core | verdict |
|---|---|---|---|---|---|
| 51986 | On a Pale Horse | dummy-unhandled | mounted speed | MOD_MOUNTED_SPEED auras of the core; effect 2 is a marker | no effect in a dungeon |
| 137005 | Death Knight | dummy-unhandled | haste shortens the global cooldown and the Rune and charge recovery | core effects 0-3; effect 4 names a critical bonus for a class mask no Blood spell has | whole |
| 197147 | Festering Wound | dummy-unhandled | Unholy's Festering Wound | no Blood ability applies it | not this specialization |
| 321076 | Kyrian | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321077 | Night Fae | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321078 | Necrolord | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321079 | Venthyr | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 444005 | Rider's Champion | dummy-unhandled | Horsemen of the Rider of the Apocalypse tree | the tree is not the build's | not this build |
| 434075 | Frenzied Bloodthirst | dummy-unhandled | Essence of the Blood Queen stacks 2 more times; Death Strike gains damage per stack | core modifiers on label 3134, which is Essence 433925; the sets reach 7 stacks | whole |
| 434100 | Vampiric Aura | dummy-unhandled | Leech +2 percent; during Lichborne doubled and shared with 4 allies in 12 yd | was: the 2 percent alone. Now Lichborne holds 434105, whose areatrigger 31915 gives 434107 to 4 allies | corrected |
| 434151 | Incite Terror | dummy-unhandled | Vampiric Strike and Heart Strike make targets take more Shadow damage | was: any melee ability gave it. Now a spell_proc row names the two strikes | corrected (too strong) |
| 1265547 | Thrill of Blood | dummy-unhandled | Mastery per Essence stack; Blood Plague damage | script spell_dk_thrill_of_blood on 433925 and core modifiers | whole |
| 137008 | Blood Death Knight | dummy-unhandled | Blood's damage and healing modifiers | core modifiers; the entries that match nothing belong to Death Coil and to label 3134 | whole |
| 462061 | Blood Death Knight | dummy-unhandled | modifiers by label 3959, 276, 289 | core; the labels hold no spell of the build | whole |
| 462062 | Death Knight | dummy-unhandled | aura 320 | handler HandleNULL; no value that the tooltip names | no effect |
| 1256916 | Blood Death Knight | dummy-unhandled | modifiers against players | the core has no PvP modifier | no effect in a dungeon |
| 48263 | Veteran of the Third War | dummy-unhandled | Stamina; damage taken | core MOD_TOTAL_STAT_PERCENTAGE and damage taken; effect 1 is Unholy's | whole |
| 194662 | Rapid Decomposition | dummy-unhandled | Blood Plague and Death and Decay tick more often; Blood Plague leeches more | core modifiers 19 (period) and 27 (amplitude), Death and Decay in its areatrigger script | whole |
| 205727 | Anti-Magic Barrier | dummy-unhandled | Anti-Magic Shell: cooldown, duration, amount | cooldown and duration by the core, amount by spell_dk_anti_magic_shell | whole |
| 316916 | Cleaving Strikes | dummy-unhandled | Heart Strike hits more enemies in Death and Decay | script on Heart Strike's target count | whole |
| 356367 | Death's Echo | dummy-unhandled | one more charge of Death's Advance, Death and Decay, Death Grip | SPELL_AURA_MOD_MAX_CHARGES of the core; effect 4 is for a label no Blood spell has | whole |
| 374261 | Unholy Bond | dummy-unhandled | runeforges stronger | core modifiers on labels 961, 962, 963 and DeathStrikeRuneforgeFactor for the rune weapons | whole |
| 374598 | Blood Draw | dummy-unhandled | below 30 percent health: drain, damage taken -10 percent, Death Strike cheaper, once in 2 minutes | aura 468 of the core triggers 374606 and 454871; spell_dk_blood_draw holds the lock-out | whole; its hit is 1.41 of the log's on few uses, not explained |
| 82246 | Parry | core | parry | core | whole |
| 434028 | Vampiric Speed | core | Death's Advance and Wraith Walk faster, allies too | core modifier; spell_dk_vampiric_speed | whole |
| 86537 | Plate Specialization | core | Stamina in plate | core | whole |
| 161797 | Riposte | core | Parry from critical strike rating | core | whole |
| 162702 | Stat Negation Aura - Strength Tank | core | stat negation | core | whole |
| 374721 | Blood Fortification | core | Stamina and armor | core | whole |
| 46585 | Raise Dead | core | a ghoul | core summon | whole |
| 47528 | Mind Freeze | core | interrupt | core | whole |
| 51052 | Anti-Magic Zone | core | zone: magic damage taken - | core areatrigger with 145629 | whole |
| 206974 | Foul Bulwark | core | Bone Shield raises maximum health | core modifier on 195181 | whole |
| 207104 | Runic Attenuation | core | swings have a chance of Runic Power | core proc with the DB2 procs per minute | whole |
| 212552 | Wraith Walk | core | speed, no roots | core | whole |
| 273946 | Hemostasis | core | Death Strike stronger per enemy hit by Blood Boil | core proc 273947 | whole |
| 276079 | Death's Reach | core | Death Grip range; a kill that gives experience resets Death Grip | range by the core; was: no reset. The log has three Death Grips in 15.1, 17.7 and 19.7 s at two charges of 25 s | corrected |
| 317133 | Improved Vampiric Blood | core | Vampiric Blood stronger and longer | core modifiers | whole |
| 374030 | Blood Scent | core | Leech | core | whole |
| 374265 | Unholy Momentum | core | Haste | core | whole |
| 374715 | Improved Bone Shield | core | Bone Shield: haste, 2 more stacks | core modifiers | whole |
| 374717 | Improved Heart Strike | core | Heart Strike damage | core modifier | whole |
| 377668 | Everlasting Bond | core | a second rune weapon, longer | core modifiers, spell_dk_dancing_rune_weapon reads the count | whole |
| 378848 | Coldthirst | core | an interrupt gives Runic Power and shortens Mind Freeze | core proc 378849 | whole |
| 389682 | Unholy Endurance | core | Lichborne longer, shorter cooldown | core modifiers | whole |
| 391395 | Iron Heart | core | Blood Shield longer and stronger | core modifiers on 77535 | whole |
| 391398 | Bloodshot | core | Blood Shield: damage done, damage taken | core modifiers on 77535 (mask 0x40) | whole |
| 391477 | Coagulopathy | core | Blood Plague: damage taken from the caster; Death Strike stacks 391481 | core modifiers and proc | whole |
| 391566 | Insidious Chill | core | swings slow the target's swings | core proc 391568 | whole |
| 391571 | Gloom Ward | core | absorbs on the death knight stronger | Unit::SpellAbsorbBonusTaken | whole |
| 454788 | Runic Protection | core | armor; critical strikes taken | core | whole |
| 454842 | Null Magic | core | magic damage taken; harmful magic shorter | core | whole |
| 458572 | Bone Collector | core | Death Grip and Gorefiend's Grasp give Bone Shield | spell_dk_bone_collector | whole |
| 1264235 | Deadly Reach | core | Death Strike hits 2 more enemies at 60 percent | core modifier on the chain targets and DB2 chain amplitude | whole |
| 49998 | Death Strike | script | heals 20 percent of the damage taken in 5 s, at least 7 percent of maximum health | was: every Death Strike read the same record again, and Coagulating Blood 463730 was never held. Now a heal from the record uses it up, a minimum heal keeps it | corrected (too strong) |
| 433901 | Vampiric Strike | script | Death Strike can turn Heart Strike into Vampiric Strike | spell_dk_vampiric_strike_passive; was: it rolled during Gift of the San'layn too | corrected (too strong) |
| 439843 | Reaper's Mark | script | Deathbringer's Reaper's Mark | the tree is not the build's | not this build |
| 434033 | Blood-Soaked Ground | referenced | Death and Decay: physical damage taken; Vampiric Strike chance | areatrigger script gives 434034; the chance is read by the roll | whole |
| 434143 | Infliction of Sorrow | referenced | Vampiric Strike extends Blood Plague | spell_dk_vampiric_strike | whole |
| 434152 | Gift of the San'layn | referenced | Gift of the San'layn during Dancing Rune Weapon | spell_dk_dancing_rune_weapon applies 434153 for the weapon's duration | whole |
| 434157 | Visceral Strength | referenced | Strength when Crimson Scourge is used | spell_dk_crimson_scourge_buff casts 461130 | whole |
| 434260 | The Blood is Life | referenced | a Blood Beast that stores and explodes | SummonBloodBeast; was: its aura 460605 was never shown | corrected (display) |
| 434261 | Pact of the San'layn | script | Shadow damage is stored in the Blood Beast | spell_dk_pact_of_the_sanlayn | whole |
| 1265574 | Transfusion | referenced | Vampiric Strike: rune weapons stronger, applications overlap | was: every application renewed all stacks. Now each stack has its own 8 s | corrected (too strong) |
| 1280658 | Inevitable | referenced | Blood Plague stronger by missing health | spell_dk_blood_plague | whole |
| 77513 | Mastery: Blood Shield | referenced | Death Strike's heal gives a shield up to a share of maximum health; attack power | spell_dk_blood_shield and CapShield; attack power by the core | whole |
| 81136 | Crimson Scourge | script | swings on Blood Plague free Death and Decay | spell_dk_crimson_scourge | whole |
| 195621 | Frost Fever | script | Frost Fever's Runic Power | no Frost Fever in the build | not this specialization |
| 48792 | Icebound Fortitude | script | damage taken -30 percent; with Bloody Fortitude more by missing health | spell_dk_icebound_fortitude, recalculated every 250 ms | whole |
| 49028 | Dancing Rune Weapon | script | weapons repeat melee attacks; parry | spell_dk_dancing_rune_weapon repeats the hits with a critical roll of its own; 81256 gives the parry | whole |
| 50842 | Blood Boil | script | Shadow damage, Blood Plague | core and spell_dk_blood_boil; the hits are 1.06 of the log's | whole |
| 55233 | Vampiric Blood | script | maximum health, healing and absorbs received | spell_dk_vampiric_blood and core | whole |
| 108199 | Gorefiend's Grasp | script | pulls and silences | spell_dk_bone_collector, spell_dk_subduing_grasp | whole |
| 114556 | Purgatory | script | prevents death for a healing absorb | spell_dk_purgatory with 116888 and 123981 | whole |
| 194878 | Icy Talons | script | Runic Power spenders raise swing speed | spell_dk_icy_talons | whole |
| 195182 | Marrowrend | script | 3 Bone Shield | spell_dk_marrowrend_apply_bone_shield (registered with arguments, so the tool misses it) | whole |
| 205723 | Red Thirst | script | Runic Power spent shortens Vampiric Blood | spell_dk_red_thirst | whole |
| 206930 | Heart Strike | script | damage around the target, Runic Power | core; spell_dk_heartbreaker | whole |
| 206967 | Will of the Necropolis | script | damage taken below 30 percent health -35 percent | was: only a hit on a death knight already below. Now the part of every hit below the limit | corrected (too weak) |
| 207167 | Blinding Sleet | script | disorients, then slows | spell_dk_blinding_sleet | whole |
| 207200 | Permafrost | script | swings give a shield | spell_dk_permafrost | whole |
| 219786 | Ossuary | referenced | Death Strike cheaper at 5 Bone Shield; maximum Runic Power | bone shield script applies 219788; core | whole |
| 221536 | Heartbreaker | referenced | Runic Power per enemy hit | was: for Heart Strike only. Vampiric Strike 433895, which replaces it, gives it too in the log | corrected (too weak) |
| 273952 | Grip of the Dead | referenced | Death and Decay slows | areatrigger script | whole |
| 273953 | Voracious | referenced | Death Strike heals more, Leech | core modifier; spell_dk_voracious | whole |
| 374049 | Suppression | script | area damage taken; more after a loss of control | core avoidance; spell_dk_suppression | whole |
| 374277 | Improved Death Strike | script | Death Strike cheaper, heals more | spell_dk_improved_death_strike picks Blood's effects | whole |
| 374504 | Brittle | script | diseases weaken the target | spell_dk_brittle | whole |
| 374574 | Rune Mastery | script | Runes used can raise Strength | spell_dk_rune_mastery | whole |
| 377637 | Insatiable Blade | referenced | Dancing Rune Weapon: cooldown, Bone Shield | core modifier; spell_dk_dancing_rune_weapon | whole |
| 391458 | Sanguine Ground | referenced | damage and healing received in Death and Decay | areatrigger script gives 391459 | whole |
| 391517 | Umbilicus Eternus | script | after Vampiric Blood an absorb from Blood Plague's damage | spell_dk_umbilicus_eternus, _talent | whole |
| 458753 | Bloodied Blade | script | parries give Strength; at the maximum a Heart Strike | spell_dk_bloodied_blade | whole |
| 1264351 | Dance of Midnight | script | Runes used can call a rune weapon | spell_dk_dance_of_midnight_summon | whole |
| 1265790 | Boiling Point | script | Heart Strike can empower Blood Boil, which echoes | spell_dk_boiling_point, _echo | whole |

Tier set 12.1: 1296650 and 1296651 (Blood Debt, Bloody Demise): spell_dk_blood_12_1_class_set_2pc and spell_dk_bloody_demise; whole.
