-- Stacking buffs that a cast spends one stack at a time (PROC_ATTR_USE_STACKS_FOR_CHARGES 16), and the Feral finisher roll.
-- Essence Burst 369299 (Preservation, Essence Attunement 375722 stacks it to 2): one stack a cast, as 359618 of the other two specs.
-- Unleash Life 73685 (Shaman): the next Riptide, Chain Heal or Healing Wave spends it. Its spell modifiers name only the last two, so
-- the class mask selects the three spells (0x100 Chain Heal, 0x10000 Healing Wave, 0x10 Riptide).
-- Crushing Combo 1261189 (Arms): one stack a Cleave.
-- Burst of Power 437121 (Mountain Thane): one stack a Bloodthirst or Shield Slam, no other melee ability.
-- Lightweaver 390993 (Holy): one stack a Prayer of Healing.
-- Crushing Combo 1261056 procs on Colossus Smash and Lightweaver 390992 on Flash Heal, the spells their tooltips name; "your next 2"
-- buffs start at their full stacks; Riptide takes Unleash Life's bonus.
-- Sudden Ambush 384667 (Feral): spell_dru_finisher_chance_per_combo_point rolls it; the second script rolled the same chance again and
-- refused every free bite.
-- Ashen Juggernaut 392536 (Warrior) is the passive talent that applies the buff 392537: spending a stack of it removes the talent at its
-- first proc.
-- Cold Blooded Killer 382245 (Rogue) is the passive talent: it procs on the critical strike of a combo point generator (script), and its
-- buff 1264297 is spent by the finishing move its spell modifier names.

DELETE FROM `spell_proc` WHERE `SpellId` IN (73685, 369299, 390993, 437121, 1261189, 1264297);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`) VALUES
(73685, 11, 256, 0, 65552, 0, 0, 1, 16),
(369299, 224, 0, 0, 0, 0, 7, 1, 24),
(390993, 6, 512, 0, 0, 0, 0, 0, 16),
(437121, 4, 0, 1536, 0, 0, 0, 1, 16),
(1261189, 4, 4194304, 0, 0, 0, 0, 1, 16),
(1264297, 8, 131072, 8392713, 0, 98304, 0, 1, 16);
UPDATE `spell_proc` SET `SpellPhaseMask`=2, `HitMask`=2, `AttributesMask`=0 WHERE `SpellId`=382245;
UPDATE `spell_proc` SET `AttributesMask`=0 WHERE `SpellId`=392536;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (382245, 390992, 437121, 1261056, 1261189);
DELETE FROM `spell_script_names` WHERE `spell_id`=61295 AND `ScriptName`='spell_sha_riptide_unleash_life';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(61295, 'spell_sha_riptide_unleash_life'),
(382245, 'spell_rog_cold_blooded_killer'),
(390992, 'spell_pri_lightweaver_proc'),
(437121, 'spell_gen_apply_full_stacks'),
(1261056, 'spell_warr_crushing_combo_proc'),
(1261189, 'spell_gen_apply_full_stacks');
