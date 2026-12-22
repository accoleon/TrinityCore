-- Stacking buffs that a cast spends one stack at a time (PROC_ATTR_USE_STACKS_FOR_CHARGES 16), and the Feral finisher roll.

-- Essence Burst 369299 (Preservation, Essence Attunement 375722 stacks it to 2): one stack a cast, as 359618 of the other two specs.
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 16 WHERE `SpellId` = 369299;

-- Unleash Life 73685 (Shaman): the next Riptide, Chain Heal or Healing Wave spends it. Its spell modifiers name only the last two, so
-- the class mask selects the three spells (0x100 Chain Heal, 0x10000 Healing Wave, 0x10 Riptide).
-- Crushing Combo 1261189 (Arms): one stack a Cleave.
-- Burst of Power 437121 (Mountain Thane): one stack a Bloodthirst or Shield Slam, no other melee ability.
-- Lightweaver 390993 (Holy): one stack a Prayer of Healing.
DELETE FROM `spell_proc` WHERE `SpellId` IN (73685,1261189,437121,390993);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(73685,0x00,11,0x00000100,0x00000000,0x00010010,0x00000000,0x0,0x0,0x0,0x1,0x0,0x10,0x0,0,0,0,0),
(1261189,0x00,4,0x00400000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x0,0x1,0x0,0x10,0x0,0,0,0,0),
(437121,0x00,4,0x00000000,0x00000600,0x00000000,0x00000000,0x0,0x0,0x0,0x1,0x0,0x10,0x0,0,0,0,0),
(390993,0x00,6,0x00000200,0x00000000,0x00000000,0x00000000,0x0,0x0,0x0,0x0,0x0,0x10,0x0,0,0,0,0);

-- Crushing Combo 1261056 procs on Colossus Smash and Lightweaver 390992 on Flash Heal, the spells their tooltips name; "your next 2"
-- buffs start at their full stacks; Riptide takes Unleash Life's bonus.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_crushing_combo_proc','spell_pri_lightweaver_proc',
    'spell_gen_apply_full_stacks','spell_sha_riptide_unleash_life');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1261056,'spell_warr_crushing_combo_proc'),
(390992,'spell_pri_lightweaver_proc'),
(1261189,'spell_gen_apply_full_stacks'),
(437121,'spell_gen_apply_full_stacks'),
(61295,'spell_sha_riptide_unleash_life');

-- Sudden Ambush 384667 (Feral): spell_dru_finisher_chance_per_combo_point rolls it; the second script rolled the same chance again and
-- refused every free bite.
DELETE FROM `spell_script_names` WHERE `spell_id` = 384667 AND `ScriptName` = 'spell_dru_sudden_ambush';

-- Ashen Juggernaut 392536 (Warrior) is the passive talent that applies the buff 392537: spending a stack of it removes the talent at its
-- first proc.
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` & ~16 WHERE `SpellId` = 392536;

-- Cold Blooded Killer 382245 (Rogue) is the passive talent: it procs on the critical strike of a combo point generator (script), and its
-- buff 1264297 is spent by the finishing move its spell modifier names.
DELETE FROM `spell_proc` WHERE `SpellId` IN (382245,1264297);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(382245,0x00,8,0x00000000,0x00000000,0x00000000,0x00000000,0x0,0x0,0x1,0x2,0x2,0x0,0x0,0,0,0,0),
(1264297,0x00,8,0x00020000,0x00801009,0x00000000,0x00018000,0x0,0x0,0x0,0x1,0x0,0x10,0x0,0,0,0,0);
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_rog_cold_blooded_killer';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (382245,'spell_rog_cold_blooded_killer');
