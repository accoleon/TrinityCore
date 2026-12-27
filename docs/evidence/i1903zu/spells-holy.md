# Holy Paladin (Lightsmith): every spell of the build

"Whole": each effect the tooltip and DB2 promise has a core handler or a script that does it. "Was/now": corrected on this branch.

| spell | name | tool | promised | done by our core | verdict |
|---|---|---|---|---|---|
| 321076 | Kyrian | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321077 | Night Fae | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321078 | Necrolord | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 321079 | Venthyr | dummy-unhandled | covenant marker | nothing reads it | no effect |
| 385633 | Auras of the Resolute | dummy-unhandled | teaches the auras | the auras are learned | whole |
| 137029 | Holy Paladin | dummy-unhandled | Holy's damage and healing modifiers | core modifiers; the entries that match nothing are for spells outside the build; spell_paladin.cpp reads its presence | whole |
| 289941 | Holy Shock | dummy-unhandled | marker for Holy Shock | nothing to do: Holy Shock is spell_pal_holy_shock | no effect |
| 428076 | Holy Paladin | dummy-unhandled | modifiers against players | the core has no PvP modifier | no effect in a dungeon |
| 462092 | Paladin | dummy-unhandled | aura 320 | handler HandleNULL; no value that the tooltip names | no effect |
| 462093 | Holy Paladin | dummy-unhandled | modifier on label 3959 | the label holds no spell of the build | no effect |
| 1258016 | Holy Paladin | dummy-unhandled | Holy's second modifier list | core modifiers; labels 2735 and 2608 hold no spell of the build | whole |
| 31821 | Aura Mastery | dummy-unhandled | the chosen aura stronger for 8 s | core modifiers on Devotion Aura's class mask; the others belong to auras not used | whole |
| 53376 | Sanctified Wrath | dummy-unhandled | Avenging Wrath 25 percent longer | core modifier; effects 1 and 2 are the other specializations' | whole |
| 53576 | Infusion of Light | dummy-unhandled | Holy Shock can empower the next Flash of Light, Judgment or Shield of the Righteous | spell_pal_infusion_of_light with 54149 | whole |
| 385427 | Obduracy | dummy-unhandled | speed, area damage taken | core; effect 2 is a tooltip value | whole |
| 385515 | Holy Aegis | dummy-unhandled | armor, critical strike chance | core; effect 2 is a tooltip value | whole |
| 387781 | Commanding Light | dummy-unhandled | Beacon of Light copies more | core modifier on 53651; effect 1 is for a label outside the build | whole |
| 469439 | Inspired Guard | dummy-unhandled | Divine Protection raises healing taken | core modifier effect 1 on 498; effect 0 is Protection's | whole |
| 1241511 | Call of the Righteous | dummy-unhandled | Avenging Wrath sooner and shorter | core modifiers; effects 2 and 3 are Avenging Crusader's | whole |
| 82242 | Parry | core | parry | core | whole |
| 115675 | Boundless Conviction | core | 5 Holy Power | core | whole |
| 123830 | Block | core | block | core | whole |
| 137026 | Paladin | core | mana, haste on charges | core | whole |
| 327977 | Judgment | core | Judgment damage | core modifier | whole |
| 433568 | Rite of Sanctification | core | armor and primary stat on the weapon | core enchant and 433550 | whole |
| 86103 | Plate Specialization | core | Intellect in plate | core | whole |
| 162701 | Stat Negation Aura - Intellect Hea | core | stat negation | core | whole |
| 376996 | Seasoned Warhorse | core | Divine Steed longer | core modifier | whole |
| 114154 | Unbreakable Spirit | core | shorter defensive cooldowns | core modifier | whole |
| 230332 | Cavalier | core | a second Divine Steed | core | whole |
| 234299 | Fist of Justice | core | Hammer of Justice sooner | core modifier | whole |
| 305394 | Unbound Freedom | core | Freedom faster, and for the paladin | core modifier; spell_pal_unbound_freedom | whole |
| 379391 | Quickened Invocation | core | Divine Toll and Holy Armaments sooner | core modifier and charge recovery | whole |
| 384909 | Improved Blessing of Protection | core | Blessing of Protection sooner | core charge recovery | whole |
| 385450 | Seal of Might | core | Mastery, Intellect | core | whole |
| 392907 | Inflorescence of the Sunwell | core | Infusion of Light has one more charge | core modifier | whole |
| 392911 | Unwavering Spirit | core | Aura Mastery sooner | core modifier | whole |
| 402964 | Sanctified Plates | core | armor, Stamina, area damage taken | core | whole |
| 414720 | Tirion's Devotion | core | Lay on Hands sooner and gives mana | core modifier and 415299 | whole |
| 417855 | Awestruck | core | critical heals stronger | core modifier | whole |
| 1265549 | Brought to Light | core | a kill heals 5 allies | core proc 1265595, spell_pal_group_heal_cap | whole |
| 1270916 | Divine Favor | core | Holy Light cheaper and faster | core modifiers | whole |
| 633 | Lay on Hands | script | heals the paladin's maximum health, Forbearance | spell_pal_lay_on_hands | whole |
| 190784 | Divine Steed | script | speed | spell_pal_divine_steed | whole |
| 427445 | Light's Guidance | script | Templar's Hammer of Light | the tree is not the build's | not this build |
| 431377 | Dawnlight | referenced | Herald of the Sun's Dawnlight | the tree is not the build's | not this build |
| 1289728 | Holy Armaments | script | Holy Bulwark and Sacred Weapon in turn | spell_pal_holy_armaments_talent; the absorbs equal the log's | whole |
| 432802 | Solidarity | referenced | an armament on an ally is on the paladin too | the armament's script | whole |
| 432821 | Shared Resolve | referenced | the aura is stronger on armament holders | script on 432496 | whole |
| 432866 | Laying Down Arms | referenced | an armament that ends shortens Lay on Hands and gives Infusion of Light | the armament's aura script | whole |
| 432919 | Valiance | referenced | Infusion of Light used shortens Holy Armaments | spell_pal_infusion_of_light | whole |
| 432964 | Divine Inspiration | script | abilities can give an armament | spell_pal_divine_inspiration | whole |
| 433011 | Blessing of the Forge | referenced | Avenging Wrath: another Sacred Weapon, spells and echoes | the summon script in HolyLightsmith | whole |
| 433106 | Divine Guidance | script | Holy Power abilities store damage and healing for the next Consecration | damage whole (1.28 in the log comparison is 2.26 stacks a Consecration against 1.94). Heal 1310389 was: allies at full health took its places, and none without an enemy near | corrected (too weak) |
| 433718 | Hammer and Anvil | script | critical Judgments heal 5 allies | spell_pal_judgment_crit_talents | whole |
| 469886 | Authoritative Rebuke | script | a dispel shortens Cleanse | spell_pal_authoritative_rebuke | whole |
| 1271387 | Masterwork | referenced | two Holy Shocks give Lesser Armaments | the Holy Shock and Crusader Strike scripts; Lesser Weapon and Bulwark counts as in the log | whole |
| 1271466 | Reflection of Radiance | referenced | a Sacred Weapon's strike or heal and a Bulwark's absorb can give Awakening | was: one roll per strike. Log: 45 in the key where one roll expects 22 and one per target 59 | corrected (too weak) |
| 1271553 | Resounding Strike | referenced | Holy Armaments sets off Hammer and Anvil | the armament's script | whole |
| 53651 | Light's Beacon | script | beacons copy healing | spell_pal_light_s_beacon | whole |
| 183997 | Mastery: Lightbringer | script | more healing the nearer the target | spell_pal_mastery_lightbringer: whole to 10 yd, none at 40 yd | whole |
| 231642 | Tower of Radiance | script | Holy Power from Flash of Light and Holy Light | spell_pal_tower_of_radiance | whole |
| 315867 | Judgment | referenced | Judgment gives Holy Power | script casts 220637 | whole |
| 1022 | Blessing of Protection | script | immune to physical damage, Forbearance | spell_pal_blessing_of_protection | whole |
| 1044 | Blessing of Freedom | script | immune to slows | core; spell_pal_unbound_freedom | whole |
| 6940 | Blessing of Sacrifice | script | takes 30 percent of the ally's damage | spell_pal_hand_of_sacrifice | whole |
| 20473 | Holy Shock | script | damage or heal, Holy Power | spell_pal_holy_shock | whole |
| 31884 | Avenging Wrath | script | damage, healing, critical strikes | core effects; the scripts add Crusade and the summon | whole |
| 85222 | Light of Dawn | script | heals 5 injured allies | spell_pal_light_of_dawn | whole |
| 115750 | Blinding Light | script | disorients | spell_pal_blinding_light | whole |
| 156910 | Beacon of Faith | script | a second beacon, both at less | spell_pal_light_s_beacon with TwoBeaconsPct | whole |
| 157047 | Saved by the Light | referenced | a damaged beacon holder gets an absorb by missing health | spell_pal_saved_by_the_light; the amounts equal the log's | whole |
| 196926 | Crusader's Might | script | Holy Shock shortens Judgment | spell_pal_crusader_might | whole |
| 197446 | Beacon of the Lightbringer | referenced | the mastery measures from the beacon too | spell_pal_mastery_lightbringer | whole |
| 199422 | Holy Ritual | referenced | Protection and Sacrifice heal | spell_pal_holy_ritual | whole |
| 223817 | Divine Purpose | script | a Holy Power ability can be free and stronger | spell_pal_divine_purpose with 223819 | whole |
| 231644 | Greater Judgment | referenced | Judgment prevents the target's next damage | was: only Judgment 275773 and a new shield replaced the last. Log: Hammer of Wrath 1241413 too, and the amounts add up | corrected (too weak) |
| 375576 | Divine Toll | script | Holy Shock on 5 targets | spell_pal_divine_toll | whole |
| 385414 | Afterimage | script | 20 Holy Power: Word of Glory echoes | spell_pal_afterimage | whole |
| 387786 | Moment of Compassion | referenced | Flash of Light stronger on a beacon | script of 19750 | whole |
| 387808 | Divine Revelations | script | Infusion of Light: Flash of Light stronger, Judgment gives mana | spell_pal_divine_revelations | whole |
| 393024 | Improved Cleanse | referenced | Cleanse: disease and poison | script of Cleanse | whole |
| 404357 | Guided Prayer | script | below 25 percent health a Word of Glory at 60 percent | spell_pal_guided_prayer; the percent in Word of Glory's script | whole |
| 406468 | Lightforged Blessing | referenced | Shield of the Righteous heals 5 allies | 403460 with spell_pal_group_heal_cap | whole |
| 414073 | Light's Conviction | referenced | Holy Shock: another charge, mana back | core and spell_pal_holy_shock | whole |
| 414113 | Righteous Judgment | referenced | Judgment casts Consecration | spell_pal_righteous_judgment, on Hammer of Wrath too | whole |
| 414443 | Shining Righteousness | referenced | Shield of the Righteous: damage, Divine Purpose | core trigger and spell_pal_divine_purpose | whole |
| 461243 | Light's Protection | referenced | beacon holders take less damage | script of the beacons | whole |
| 461278 | Extrication | referenced | Word of Glory and Light of Dawn: critical chance by missing health | script of both | whole |
| 469411 | A Just Reward | script | a dispel heals | spell_pal_a_just_reward | whole |
| 469434 | Selfless Healer | script | heals on others stronger, and for the paladin | spell_pal_holy_light_heals, spell_pal_selfless_healer_holy | whole |
| 469780 | Lead the Charge | script | Divine Steed shortens an ally's movement ability | spell_pal_lead_the_charge | whole |
| 1241288 | Hammer of Wrath | referenced | Avenging Wrath turns Judgment into Hammer of Wrath | script overrides Judgment with 1241413 | whole |
| 1241358 | Empyrean Legacy | script | a critical Judgment gives Word of Glory a Light of Dawn | spell_pal_judgment_crit_talents | whole |
| 1241805 | Glistening Radiance | referenced | beacon holders at full health gather a shield up to 6 percent | was: the shield never went above one step of 2 percent. Log: 2, 4 and 6 percent | corrected (too weak) |
| 1241945 | Blessing of Dusk | script | less damage taken by missing health | spell_pal_blessing_of_dusk | whole |
| 1241958 | Vengeful Wrath | referenced | Hammer of Wrath stronger by missing health | spell_pal_vengeful_wrath | whole |
| 1242008 | Hand of Divinity | referenced | Avenging Wrath: Holy Lights instant and cheap | the Avenging Wrath script gives 414273 | whole |
| 1245368 | Beacon of the Savior | script | every 8 s an absorb on the holder | spell_pal_beacon_of_the_savior_absorb | whole |
| 1271016 | Seek Deliverance | referenced | Mastery outside Avenging Wrath, speed in it | script by the id | whole |
| 1277443 | Armory of Light | script | with a shield 15 percent to block a spell for 20 percent | spell_pal_armory_of_light | whole |
| 1277651 | Rising Sunlight | script | healing by the beacon holders' health | spell_pal_rising_sunlight | whole |

Tier set 12.1: 1296656 is two core modifiers (points of effect 0 and of effect 3) on Infusion of Light 54149; 1296657 is spell_pal_holy_12_1_class_set_4pc (Infusion of Light from Judgment and Holy Light); whole.
