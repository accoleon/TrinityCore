-- Holy Priest: Mastery: Echo of Light, Ultimate Serenity's heal, Benediction (the upgraded Flash Heal and its grants),
-- Cosmic Ripple, and Lasting Words' Renew on the allies Ultimate Serenity heals.
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN (
  (77485,'spell_pri_mastery_echo_of_light'),
  (77489,'spell_pri_echo_of_light_heal'),
  (2050,'spell_pri_holy_word_serenity_talents'),
  (1250581,'spell_pri_ultimate_serenity_heal'),
  (1250581,'spell_pri_lasting_words_sanctify'),
  (1262763,'spell_pri_benediction_heal'),
  (33110,'spell_pri_benediction_mending'),
  (238136,'spell_pri_cosmic_ripple'),
  (243241,'spell_pri_cosmic_ripple_heal'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
  (77485,'spell_pri_mastery_echo_of_light'),
  (77489,'spell_pri_echo_of_light_heal'),
  (2050,'spell_pri_holy_word_serenity_talents'),
  (1250581,'spell_pri_ultimate_serenity_heal'),
  (1250581,'spell_pri_lasting_words_sanctify'),
  (1262763,'spell_pri_benediction_heal'),
  (33110,'spell_pri_benediction_mending'),
  (238136,'spell_pri_cosmic_ripple'),
  (243241,'spell_pri_cosmic_ripple_heal');
