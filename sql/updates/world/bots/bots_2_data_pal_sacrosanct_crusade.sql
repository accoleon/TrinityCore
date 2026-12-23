-- Sacrosanct Crusade 431730 (Templar) and its hidden passive 461926.
-- 431730: DB2 SpellAuraOptions ProcTypeMask2=4 (cast successful), chance 100, ProcCategoryRecovery 5000, six DUMMY effects
-- with no trigger spell: it procked on every cast and only logged "does not have triggered spell". SpellFamilyMask0
-- 0x08000000 (family 10) covers Divine Toll 375576, Wake of Ashes 255937, Hammer of Light 427453 and its cleave 429826;
-- spell_pal_sacrosanct_crusade keeps the spec's barrier trigger (Divine Toll for Protection, Wake of Ashes for Retribution).
-- 461926: DB2 ProcTypeMask1=0x4000 (deal helpful spell), ProcCategoryRecovery 1000: heals at hit only, triggered heals
-- included (AttributesMask 0x2 PROC_ATTR_TRIGGERED_CAN_PROC); spell_pal_sacrosanct_crusade_overheal keeps the heal 461885.
-- Cooldown 1 (ms): a 0 falls back to the DB2 proc cooldown, and each trigger must fire every time.
-- ProcFlags/Chance/Charges 0 = DB2 defaults. SpellPhaseMask 1 = cast, 2 = hit.
-- Sacrosanct Crusade: Divine Toll / Wake of Ashes casts
-- Sacrosanct Crusade passive: heals at hit (461885)

DELETE FROM `spell_proc` WHERE `SpellId` IN (431730, 461926);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Cooldown`) VALUES
(431730, 10, 134217728, 7, 1, 0, 1),
(461926, 0, 0, 2, 2, 2, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (429826, 431730, 461926);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(429826, 'spell_pal_hammer_of_light_cleave'),
(431730, 'spell_pal_sacrosanct_crusade'),
(461926, 'spell_pal_sacrosanct_crusade_overheal');
