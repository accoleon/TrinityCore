-- 154436 (Stance of the Spirited Crane) is absent from 12.x client data, so the 117952 script (its only job: cast 123333 while the caster has 154436) fails Validate(); the periodic damage needs no script

DELETE FROM `spell_script_names` WHERE `spell_id`=117952 AND `ScriptName`='spell_monk_crackling_jade_lightning';
