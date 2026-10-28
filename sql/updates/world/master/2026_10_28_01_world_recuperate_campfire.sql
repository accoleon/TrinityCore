-- Recuperate (1231411) campfire: leaving it clears the caster's lockout aura
UPDATE `areatrigger_create_properties` SET `ScriptName`='at_gen_recuperate' WHERE `Id`=38187 AND `IsCustom`=0;
